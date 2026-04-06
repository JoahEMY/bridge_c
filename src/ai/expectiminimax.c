/**
 * @file expectiminimax.c
 * @brief ExpectiMinimax with alpha-beta pruning on sim_node_t (F30, F32).
 *
 * Operates on sim_node_t (all hands known) + search_context_t (immutable).
 * Three node types: MAX (declarer/dummy), MIN (defenders), CHANCE (trick end).
 */

#include "ai/expectiminimax.h"
#include "ai/ai_view.h"
#include "ai/determinization.h"
#include "ai/search_config.h"
#include "core/card.h"
#include "core/type.h"
#include <float.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Legal moves on sim_node_t                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief Collect legal cards for the current player in a sim_node_t.
 *
 * Follows the same rules as game_is_legal_move():
 *  - Must have the card.
 *  - Must follow suit if possible.
 *
 * @param node  Current sim node.
 * @param ctx   Search context (trump for void check).
 * @param out   Output array (13 slots minimum).
 * @return      Number of legal cards.
 */
static int
sim_legal_moves (const sim_node_t *node, const search_context_t *ctx,
                 card_t out[13])
{
  (void)ctx;
  direction_t player = node->current_player;
  const hand_t *hand = &node->hands[player];
  int n = 0;

  /* Find the led suit (first non-invalid card in current trick) */
  color_t led_suit = (color_t)-1;
  bool trick_open = true;

  for (int p = 0; p < 4; p++)
    {
      if (node->current_trick.cards[p].id != -1)
        {
          /* Validate leader is in bounds and has valid card */
          direction_t leader = node->current_trick.leader;
          if (leader >= 0 && leader < 4
              && node->current_trick.cards[leader].id != -1)
            {
              led_suit = node->current_trick.cards[leader].color;
            }
          trick_open = false;
          break;
        }
    }

  /* If must follow suit and can */
  if (!trick_open && led_suit >= 0 && led_suit <= SPADE
      && hand_has_color (hand, led_suit))
    {
      suit_bitboard_t bits = hand->suits[led_suit];
      for (int bit = 0; bit <= 12; bit++)
        if (bits & (suit_bitboard_t)(1u << bit))
          out[n++] = card_create (led_suit, (value_t)(bit + 2));
      return n;
    }

  /* Otherwise all cards in hand are legal */
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      suit_bitboard_t bits = hand->suits[suit];
      for (int bit = 0; bit <= 12; bit++)
        if (bits & (suit_bitboard_t)(1u << bit))
          out[n++] = card_create ((color_t)suit, (value_t)(bit + 2));
    }

  return n;
}

/* ------------------------------------------------------------------ */
/*  Trick winner on sim_node_t                                         */
/* ------------------------------------------------------------------ */

/**
 * @brief Determine the winner of the completed trick in a sim_node_t.
 *
 * @param node  Sim node with all 4 cards played.
 * @param ctx   Search context (trump).
 * @return      Direction of the winner.
 */
static direction_t
sim_trick_winner (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t lead = node->current_trick.leader;
  card_t best = node->current_trick.cards[lead];
  direction_t winner = lead;

  for (int i = 0; i < 4; i++)
    {
      if ((direction_t)i == lead)
        continue;

      card_t c = node->current_trick.cards[i];
      if (c.id == -1)
        continue;

      if (!card_best (best, c, ctx->trump))
        {
          best = c;
          winner = (direction_t)i;
        }
    }

  return winner;
}

/* ------------------------------------------------------------------ */
/*  Apply a card to a sim_node_t                                       */
/* ------------------------------------------------------------------ */

/**
 * @brief Apply one card play to a sim_node_t, returning the next state.
 *
 * Removes the card from the player's hand, adds it to the trick,
 * and resolves the trick if all 4 cards have been played.
 *
 * @param node   Current state.
 * @param ctx    Search context.
 * @param card   Card to play.
 * @return       Updated sim_node_t.
 */
static sim_node_t
sim_apply_card (const sim_node_t *node, const search_context_t *ctx,
                card_t card)
{
  sim_node_t next = *node;

  direction_t player = next.current_player;

  /* Remove card from hand */
  hand_remove_card (&next.hands[player], card);

  /* Count cards already in trick */
  int cards_in_trick = 0;
  for (int p = 0; p < 4; p++)
    if (next.current_trick.cards[p].id != -1)
      cards_in_trick++;

  /* Record leader on first card */
  if (cards_in_trick == 0)
    next.current_trick.leader = player;

  /* Place the card */
  next.current_trick.cards[player] = card;
  cards_in_trick++;

  if (cards_in_trick == 4)
    {
      /* Resolve trick */
      direction_t winner = sim_trick_winner (&next, ctx);

      if (winner == NORTH || winner == SOUTH)
        next.tricks_ns++;
      else
        next.tricks_ew++;

      /* Clear trick for next one */
      for (int p = 0; p < 4; p++)
        next.current_trick.cards[p].id = -1;

      /* Reset leader to winner (who leads next trick) */
      next.current_trick.leader = winner;
      next.current_player = winner;
    }
  else
    {
      next.current_player = get_next_player (player);
    }

  return next;
}

/* ------------------------------------------------------------------ */
/*  Terminal check                                                      */
/* ------------------------------------------------------------------ */

/**
 * @brief Check whether a sim_node_t has reached the end of the deal.
 *
 * The deal is over when all hands are empty.
 *
 * @param node  Sim node to check.
 * @return      true if no cards remain.
 */
static bool
sim_is_finished (const sim_node_t *node)
{
  for (int p = 0; p < 4; p++)
    if (hand_count (&node->hands[p]) > 0)
      return false;

  /* Also check that no card is on the table */
  for (int p = 0; p < 4; p++)
    if (node->current_trick.cards[p].id != -1)
      return false;

  return true;
}

/* ------------------------------------------------------------------ */
/*  Node type                                                           */
/* ------------------------------------------------------------------ */

node_type_t
expectiminimax_node_type (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t current = node->current_player;
  direction_t dummy = get_partner (ctx->declarer);

  /* CHANCE: trick just ended (all cards invalid = fresh trick),
   * but this is handled by sim_apply_card setting current_player
   * to the winner. We keep NODE_CHANCE for the boundary where the
   * current trick is empty and it's the winner's turn to lead. */
  bool trick_empty = true;
  for (int p = 0; p < 4; p++)
    if (node->current_trick.cards[p].id != -1)
      {
        trick_empty = false;
        break;
      }

  if (trick_empty && (node->tricks_ns + node->tricks_ew) > 0
      && (node->tricks_ns + node->tricks_ew) < 13)
    return NODE_CHANCE;

  if (current == ctx->declarer || current == dummy)
    return NODE_MAX;

  return NODE_MIN;
}

/* ------------------------------------------------------------------ */
/*  Core recursive function                                             */
/* ------------------------------------------------------------------ */

float
expectiminimax (const sim_node_t *node, const search_context_t *ctx, int depth,
                float alpha, float beta, search_config_t *cfg)
{
  /* Time budget exhausted */
  if (search_time_exceeded (cfg))
    return (float)cfg->ai->heuristic (node, ctx);

  /* Terminal: deal finished */
  if (sim_is_finished (node))
    return (float)cfg->ai->heuristic (node, ctx);

  /* Depth limit reached */
  if (depth == 0)
    return (float)cfg->ai->heuristic (node, ctx);

  /* Collect legal moves */
  card_t legal[13];
  int n = sim_legal_moves (node, ctx, legal);

  if (n == 0)
    return (float)cfg->ai->heuristic (node, ctx);

  node_type_t type = expectiminimax_node_type (node, ctx);

  /* MAX node */
  if (type == NODE_MAX)
    {
      float best = -FLT_MAX;
      for (int i = 0; i < n; i++)
        {
          if (search_time_exceeded (cfg))
            break;

          sim_node_t next = sim_apply_card (node, ctx, legal[i]);
          float score
              = expectiminimax (&next, ctx, depth - 1, alpha, beta, cfg);
          if (score > best)
            best = score;
          if (best > alpha)
            alpha = best;
          if (alpha >= beta)
            return best;
        }
      return best;
    }

  /* MIN node */
  if (type == NODE_MIN)
    {
      float worst = FLT_MAX;
      for (int i = 0; i < n; i++)
        {
          if (search_time_exceeded (cfg))
            break;

          sim_node_t next = sim_apply_card (node, ctx, legal[i]);
          float score
              = expectiminimax (&next, ctx, depth - 1, alpha, beta, cfg);
          if (score < worst)
            worst = score;
          if (worst < beta)
            beta = worst;
          if (alpha >= beta)
            return worst;
        }
      return worst;
    }

  /* CHANCE node: uniform average */
  {
    float total = 0.0f;
    float prob = 1.0f / (float)n;
    for (int i = 0; i < n; i++)
      {
        if (search_time_exceeded (cfg))
          break;

        sim_node_t next = sim_apply_card (node, ctx, legal[i]);
        total += prob
                 * expectiminimax (&next, ctx, depth - 1, -FLT_MAX, FLT_MAX,
                                   cfg);
      }
    return total;
  }
}

/* ------------------------------------------------------------------ */
/*  best_play_expecti                                                   */
/* ------------------------------------------------------------------ */

card_t
best_play_expecti (const ai_view_t *view, search_config_t *cfg)
{
  search_context_t ctx = search_context_build (view);

  /* Collect legal moves from the AI's own hand */
  sim_node_t root_node;
  memset (&root_node, 0, sizeof (root_node));
  root_node.hands[view->ai_player] = view->own_hand;
  root_node.hands[get_partner (view->declarer)] = view->dummy_hand;
  root_node.current_trick = view->current_trick;
  root_node.current_player = view->current_player;
  root_node.tricks_ns = view->tricks_won[NORTH] + view->tricks_won[SOUTH];
  root_node.tricks_ew = view->tricks_won[EAST] + view->tricks_won[WEST];

  card_t legal[13];
  int n = sim_legal_moves (&root_node, &ctx, legal);

  if (n == 0)
    {
      card_t inv = { .id = -1 };
      return inv;
    }
  if (n == 1)
    return legal[0];

  float totals[13];
  memset (totals, 0, sizeof (totals));

  for (int w = 0; w < N_WORLDS; w++)
    {
      if (search_time_exceeded (cfg))
        break;

      sim_node_t world = sample_world (view);

      for (int i = 0; i < n; i++)
        {
          if (search_time_exceeded (cfg))
            break;

          sim_node_t next = sim_apply_card (&world, &ctx, legal[i]);
          totals[i] += expectiminimax (&next, &ctx, cfg->max_depth, -FLT_MAX,
                                       FLT_MAX, cfg);
        }
    }

  int best = 0;
  for (int i = 1; i < n; i++)
    if (totals[i] > totals[best])
      best = i;

  return legal[best];
}

/* ------------------------------------------------------------------ */
/*  Public wrappers needed by iterative.c and pimc.c                   */
/* ------------------------------------------------------------------ */

int
sim_legal_moves_pub (const sim_node_t *node, const search_context_t *ctx,
                     card_t out[13])
{
  return sim_legal_moves (node, ctx, out);
}

float
expectiminimax_from_card (const sim_node_t *node, const search_context_t *ctx,
                          card_t card, int depth, search_config_t *cfg)
{
  if (cfg->debug)
    fprintf (stdout,
             "[DEBUG]         expectiminimax_from_card: card=%c%d, depth=%d\n",
             "CDHS"[card.color], card.value, depth);

  sim_node_t next = sim_apply_card (node, ctx, card);

  if (cfg->debug)
    fprintf (stdout, "[DEBUG]         sim_apply_card complete, calling "
                     "expectiminimax...\n");

  float result = expectiminimax (&next, ctx, depth, -FLT_MAX, FLT_MAX, cfg);

  if (cfg->debug)
    fprintf (stdout, "[DEBUG]         expectiminimax returned %.2f\n", result);

  return result;
}

sim_node_t
sim_apply_card_pub (const sim_node_t *node, const search_context_t *ctx,
                    card_t card)
{
  return sim_apply_card (node, ctx, card);
}
