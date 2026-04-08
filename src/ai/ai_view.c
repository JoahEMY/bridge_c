/**
 * @file ai_view.c
 * @brief Construction of ai_view_t from game_t (F29-F36).
 *
 * Builds the AI-visible snapshot once before any search begins.
 * Derives known_void from the played_tricks history and computes
 * the unseen_cards pool used by the sampler.
 *
 * This is the only place where the AI module is allowed to read
 * from game_t directly. Every other module works exclusively with
 * ai_view_t, ai_node_t, sim_node_t and search_context_t.
 */

#include "ai/ai_view.h"
#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include "ui/utils/utils.h"
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Derive known_void flags from the played tricks history.
 *
 * A player is known void in a suit if they ever failed to follow suit
 * during play. We detect this by checking each completed trick: if a
 * player played a card of a different color than the led suit, and
 * the led suit is not their trump, they are void in the led suit.
 *
 * @param view  View being constructed (known_void is written here).
 */
static void
derive_known_void (ai_view_t *view)
{
  /* Initialise all to zero (no known void) */
  memset (view->known_void, 0, sizeof (view->known_void));

  for (int t = 0; t < view->played_trick_count; t++)
    {
      const played_trick_t *trick = &view->played_tricks[t];
      color_t led = trick->cards[trick->leader].color;

      for (int p = 0; p < 4; p++)
        {
          card_t c = trick->cards[p];
          if (c.id == -1)
            continue;

          /* If this player did not follow the led suit, they are void */
          if (c.color != led)
            view->known_void[p][led]
                = (suit_bitboard_t)0x1FFF; /* all 13 bits */
        }
    }
}

/**
 * @brief Build the unseen_cards pool.
 *
 * Unseen cards = all 52 cards minus:
 *   - The AI's own hand
 *   - The dummy's hand (visible once play starts)
 *   - All cards in completed tricks
 *   - Cards already played in the current (incomplete) trick
 *
 * @param view  View being constructed (unseen_cards is written here).
 */
static void
build_unseen_cards (ai_view_t *view, bool debug)
{
  hand_init (&view->unseen_cards);

  if (debug)
    fprintf (stdout, "[DEBUG] build_unseen_cards: checking 52 cards...\n");

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      for (int bit = 0; bit <= 12; bit++)
        {
          card_t c = card_create ((color_t)suit, (value_t)(bit + 2));

          /* Skip own hand */
          if (hand_has_card (&view->own_hand, c))
            {
              if (debug)
                fprintf (stdout, "[DEBUG]   Card %c%d in own_hand, skipping\n",
                         "CDHS"[c.color], c.value);
              continue;
            }

          /* Skip dummy hand (visible) */
          if (view->dummy_visible && hand_has_card (&view->dummy_hand, c))
            {
              if (debug)
                fprintf (stdout,
                         "[DEBUG]   Card %c%d in dummy_hand, skipping\n",
                         "CDHS"[c.color], c.value);
              continue;
            }

          /* Skip cards in completed tricks */
          bool played = false;
          for (int t = 0; t < view->played_trick_count && !played; t++)
            for (int p = 0; p < 4 && !played; p++)
              if (card_is_equal (view->played_tricks[t].cards[p], c))
                played = true;

          if (played)
            continue;

          /* Skip cards already on the table in the current trick */
          bool on_table = false;
          for (int p = 0; p < 4 && !on_table; p++)
            if (view->current_trick.cards[p].id != -1
                && card_is_equal (view->current_trick.cards[p], c))
              on_table = true;

          if (on_table)
            continue;

          hand_add_card (&view->unseen_cards, c);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

ai_view_t
ai_view_build (const game_t *state)
{
  ai_view_t view;
  memset (&view, 0, sizeof (view));

  direction_t ai = state->current_player;
  direction_t dummy = state->dummy;

  if (state->settings.debug)
    {
      fprintf (stdout, "[DEBUG] ai_view_build: ai=%s, dummy=%s, declarer=%s\n",
               direction_to_string (ai), direction_to_string (dummy),
               direction_to_string (state->declarer));
      fprintf (stdout,
               "[DEBUG]   ai.is_ai=%d, dummy.is_ai=%d, declarer.is_ai=%d\n",
               state->player_list[ai].is_ai, state->player_list[dummy].is_ai,
               state->player_list[state->declarer].is_ai);
    }

  /* --- Identity --- */
  view.ai_player = ai;
  view.phase = state->phase;

  /* --- Visible hands --- */
  view.own_hand = state->player_list[ai].hand;
  view.dummy_visible = (state->phase == PHASE_PLAY);
  if (view.dummy_visible)
    {
      view.dummy_hand = state->player_list[dummy].hand;
      if (state->settings.debug)
        {
          fprintf (stdout,
                   "[DEBUG]   Setting own_hand from player %s (cards=%d)\n",
                   direction_to_string (ai), hand_count (&view.own_hand));
          fprintf (stdout,
                   "[DEBUG]   Setting dummy_hand from player %s (cards=%d)\n",
                   direction_to_string (dummy), hand_count (&view.dummy_hand));
          if (ai == dummy)
            fprintf (
                stdout,
                "[DEBUG]   WARNING: ai == dummy, both hands are the same!\n");
        }
    }
  else
    hand_init (&view.dummy_hand);

  /* --- Contract --- */
  view.trump = state->trump;
  view.contract_level = state->contract_level;
  view.declarer = state->declarer;
  view.vulnerability = state->vulnerability;
  view.ns_score = state->ns_score;
  view.ew_score = state->ew_score;

  /* --- Current state --- */
  view.current_player = state->current_player;
  view.current_trick = state->current_trick;

  for (int p = 0; p < 4; p++)
    {
      view.tricks_won[p] = state->player_list[p].tricks_won;
      view.cards_left[p] = hand_count (&state->player_list[p].hand);
    }

  /* --- Public history --- */
  view.played_trick_count = state->played_trick_count;
  memcpy (view.played_tricks, state->played_tricks,
          state->played_trick_count * sizeof (played_trick_t));

  /* --- Derived inference --- */
  if (state->settings.debug)
    fprintf (stdout, "[DEBUG]   About to derive_known_void...\n");

  derive_known_void (&view);

  if (state->settings.debug)
    fprintf (stdout, "[DEBUG]   About to build_unseen_cards...\n");

  build_unseen_cards (&view, state->settings.debug);

  if (state->settings.debug)
    fprintf (stdout, "[DEBUG]   unseen_cards built: %d cards\n",
             hand_count (&view.unseen_cards));

  return view;
}

/* ------------------------------------------------------------------ */
/*  ai_view_t → ai_node_t                                              */
/* ------------------------------------------------------------------ */

ai_node_t
ai_node_from_view (const ai_view_t *view)
{
  ai_node_t node;

  node.ai_player = view->ai_player;
  node.phase = view->phase;
  node.own_hand = view->own_hand;
  node.dummy_hand = view->dummy_hand;
  node.dummy_visible = view->dummy_visible;
  node.trump = view->trump;
  node.contract_level = view->contract_level;
  node.declarer = view->declarer;
  node.vulnerability = view->vulnerability;
  node.current_player = view->current_player;
  node.current_trick = view->current_trick;

  memcpy (node.tricks_won, view->tricks_won, sizeof (node.tricks_won));
  memcpy (node.cards_left, view->cards_left, sizeof (node.cards_left));
  memcpy (node.known_void, view->known_void, sizeof (node.known_void));

  node.unseen_cards = view->unseen_cards;

  return node;
}

/* ------------------------------------------------------------------ */
/*  search_context_t builder                                            */
/* ------------------------------------------------------------------ */

search_context_t
search_context_build (const ai_view_t *view)
{
  search_context_t ctx;

  ctx.trump = view->trump;
  ctx.contract_level = view->contract_level;
  ctx.declarer = view->declarer;
  ctx.vulnerability = view->vulnerability;

  return ctx;
}
