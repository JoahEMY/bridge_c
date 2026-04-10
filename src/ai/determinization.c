/**
 * @file determinization.c
 * @brief Simple determinisation using ai_view_t (F34).
 *
 * Distributes unseen_cards randomly to hidden players, respecting
 * known_void constraints derived from the play history.
 * Returns a sim_node_t with all four hands fully known.
 */

#include "ai/determinization.h"
#include "ai/ai_view.h"
#include "core/card.h"
#include "core/type.h"
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Collect all cards from a hand into a flat array.
 */
static int
hand_to_array (const hand_t *hand, card_t out[13])
{
  int n = 0;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      suit_bitboard_t bits = hand->suits[suit];
      for (int bit = 0; bit <= 12; bit++)
        if (bits & (suit_bitboard_t)(1u << bit))
          out[n++] = card_create ((color_t)suit, (value_t)(bit + 2));
    }
  return n;
}

/**
 * @brief Fisher-Yates shuffle of a card array.
 */
static void
shuffle_cards (card_t *cards, int n)
{
  for (int i = n - 1; i > 0; i--)
    {
      int j = rand () % (i + 1);
      card_t tmp = cards[i];
      cards[i] = cards[j];
      cards[j] = tmp;
    }
}

/**
 * @brief Check whether a card is acceptable for a given player.
 *
 * Rejects a card if the player is known void in its suit.
 */
static bool
card_acceptable (const ai_view_t *view, direction_t player, card_t c)
{
  return view->known_void[player][c.color] == 0;
}

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

sim_node_t
sample_world (const ai_view_t *view)
{
  sim_node_t node;
  memset (&node, 0, sizeof (node));

  direction_t ai = view->ai_player;
  direction_t dummy = get_partner (view->declarer);

  /* Copy the known hands */
  node.hands[ai] = view->own_hand;
  if (view->dummy_visible)
    node.hands[dummy] = view->dummy_hand;

  node.current_trick = view->current_trick;
  node.current_player = view->current_player;
  node.tricks_ns = view->tricks_won[NORTH] + view->tricks_won[SOUTH];
  node.tricks_ew = view->tricks_won[EAST] + view->tricks_won[WEST];

  /* Collect unseen cards into a flat array */
  card_t pool[52];
  int n_pool = hand_to_array (&view->unseen_cards, pool);

  if (n_pool == 0)
    return node;

  /* Shuffle the pool */
  shuffle_cards (pool, n_pool);

  /* Hidden players: everyone except ai and dummy.
   * Normally 2 players, but when dummy is playing (ai == dummy) there are 3.
   */
  direction_t hidden[4];
  int n_hidden = 0;
  for (int p = 0; p < 4; p++)
    {
      if ((direction_t)p == ai)
        continue;
      if ((direction_t)p == dummy)
        continue;
      hidden[n_hidden++] = (direction_t)p;
    }

  for (int i = 0; i < n_hidden; i++)
    hand_init (&node.hands[hidden[i]]);

  /* Distribute with known_void filtering.
   * First pass: respect known_void.
   * Second pass (fallback): fill remaining slots unrestricted. */
  int pool_idx = 0;

  for (int i = 0; i < n_hidden; i++)
    {
      direction_t p = hidden[i];
      int need = view->cards_left[p];
      int assigned = 0;

      /* First pass: void-aware */
      for (int j = pool_idx; j < n_pool && assigned < need; j++)
        {
          if (card_acceptable (view, p, pool[j]))
            {
              hand_add_card (&node.hands[p], pool[j]);
              card_t tmp = pool[j];
              pool[j] = pool[pool_idx];
              pool[pool_idx] = tmp;
              pool_idx++;
              assigned++;
            }
        }

      /* Second pass: fallback */
      while (assigned < need && pool_idx < n_pool)
        {
          hand_add_card (&node.hands[p], pool[pool_idx++]);
          assigned++;
        }
    }

  /* Safety net: if cards_left was inconsistent with n_pool, some cards
   * may remain unassigned in the pool. Distribute them to the last hidden
   * player to guarantee every card lands in a hand and sim_is_finished()
   * can eventually return true. Without this, the search loops forever on
   * a card that belongs to no one. */
  if (n_hidden > 0)
    {
      while (pool_idx < n_pool)
        hand_add_card (&node.hands[hidden[n_hidden - 1]], pool[pool_idx++]);
    }

  return node;
}