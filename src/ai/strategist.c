/**
 * @file strategist.c
 * @brief Strategist heuristic on sim_node_t (F31).
 */

#include "ai/strategist.h"
#include "ai/ai_view.h"
#include "core/card.h"
#include "core/type.h"

static bool
holds_master (const sim_node_t *node, direction_t player, color_t suit)
{
  suit_bitboard_t all = 0;
  for (int p = 0; p < 4; p++)
    all |= node->hands[p].suits[suit];

  for (int bit = 12; bit >= 0; bit--)
    {
      suit_bitboard_t mask = (suit_bitboard_t)(1u << bit);
      if (!(all & mask))
        continue;
      return (node->hands[player].suits[suit] & mask) != 0;
    }
  return false;
}

static int
suit_length (const sim_node_t *node, direction_t player, color_t suit)
{
  return __builtin_popcount (node->hands[player].suits[suit]);
}

direction_t
ai_get_danger_hand (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t west = (direction_t)((ctx->declarer + 1) % 4);
  direction_t east = (direction_t)((ctx->declarer + 3) % 4);
  int dw = 0, de = 0;

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      int lw = suit_length (node, west, (color_t)suit);
      int le = suit_length (node, east, (color_t)suit);
      if (lw >= 4)
        dw += lw * 20;
      if (le >= 4)
        de += le * 20;
      if (holds_master (node, west, (color_t)suit))
        dw += 30;
      if (holds_master (node, east, (color_t)suit))
        de += 30;
    }
  return (dw >= de) ? west : east;
}

int
ai_count_entries_to_dummy (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t dummy = get_partner (ctx->declarer);
  int entries = 0;

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (holds_master (node, dummy, (color_t)suit))
        {
          entries++;
          continue;
        }

      if ((color_t)suit != ctx->trump && ctx->trump != NO_TRUMP)
        {
          int dt = suit_length (node, dummy, ctx->trump);
          int dc = suit_length (node, ctx->declarer, ctx->trump);
          if (dt > 0 && dt < dc)
            {
              entries++;
              break;
            }
        }
    }
  return entries;
}

int
heuristic_strategist (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t declarer = ctx->declarer;
  direction_t dummy = get_partner (declarer);
  direction_t danger = ai_get_danger_hand (node, ctx);
  direction_t safe
      = (direction_t)((danger == (direction_t)((declarer + 1) % 4))
                          ? (declarer + 3) % 4
                          : (declarer + 1) % 4);

  int decl_tricks = (declarer == NORTH || declarer == SOUTH) ? node->tricks_ns
                                                             : node->tricks_ew;
  int score = 0;

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (holds_master (node, declarer, (color_t)suit)
          || holds_master (node, dummy, (color_t)suit))
        score += 50;
      else
        score -= 50;
    }

  score += ai_count_entries_to_dummy (node, ctx) * 45;

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (suit_length (node, dummy, (color_t)suit) >= 4
          && !holds_master (node, dummy, (color_t)suit))
        score -= 70;
    }

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (holds_master (node, safe, (color_t)suit))
        score += 60;
      if (holds_master (node, danger, (color_t)suit))
        score -= 80;
    }

  direction_t west = (direction_t)((declarer + 1) % 4);
  direction_t east = (direction_t)((declarer + 3) % 4);

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      bool ws = holds_master (node, west, (color_t)suit);
      bool es = holds_master (node, east, (color_t)suit);
      if (ws && !es)
        score += 40;
      if (es && !ws)
        score += 40;
    }

  score += decl_tricks * 60;
  return score;
}
