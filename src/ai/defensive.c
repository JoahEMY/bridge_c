/**
 * @file defensive.c
 * @brief Defensive heuristic on sim_node_t (F31).
 */

#include "ai/defensive.h"
#include "ai/ai_view.h"
#include "core/card.h"
#include "core/type.h"

static int
sure_tricks_in_suit (const sim_node_t *node, direction_t player, color_t suit)
{
  suit_bitboard_t my = node->hands[player].suits[suit];
  if (my == 0)
    return 0;

  suit_bitboard_t all = 0;
  for (int p = 0; p < 4; p++)
    all |= node->hands[p].suits[suit];

  int sure = 0;
  suit_bitboard_t remaining = all;

  for (int bit = 12; bit >= 0 && my != 0; bit--)
    {
      suit_bitboard_t mask = (suit_bitboard_t)(1u << bit);
      if (!(remaining & mask))
        continue;
      if (my & mask)
        {
          sure++;
          my &= ~mask;
        }
      else
        break;
      remaining &= ~mask;
    }
  return sure;
}

static bool
has_finesse_dependency (const sim_node_t *node, direction_t player,
                        color_t suit)
{
  suit_bitboard_t hand = node->hands[player].suits[suit];
  bool has_q = (hand & (1u << (QUEEN - 2))) != 0;
  bool has_k = (hand & (1u << (KING - 2))) != 0;
  return has_q && !has_k;
}

int
heuristic_defensive (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t declarer = ctx->declarer;
  direction_t dummy = get_partner (declarer);
  bool vul = (ctx->vulnerability == VULN_ALL)
             || (ctx->vulnerability == VULN_NS
                 && (declarer == NORTH || declarer == SOUTH))
             || (ctx->vulnerability == VULN_EW
                 && (declarer == EAST || declarer == WEST));

  int decl_tricks = (declarer == NORTH || declarer == SOUTH) ? node->tricks_ns
                                                             : node->tricks_ew;
  int tricks_needed = 6 + ctx->contract_level;

  int sure = 0;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      sure += sure_tricks_in_suit (node, declarer, (color_t)suit);
      sure += sure_tricks_in_suit (node, dummy, (color_t)suit);
    }

  int guaranteed = decl_tricks + sure;
  int score = 0;

  if (guaranteed >= tricks_needed)
    {
      score += guaranteed * 100;
      score += 300; /* safety bonus */
    }
  else
    {
      int shortfall = tricks_needed - guaranteed;
      score -= shortfall * (vul ? 150 : 75);
    }

  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (has_finesse_dependency (node, declarer, (color_t)suit))
        score -= vul ? 80 : 40;
      if (has_finesse_dependency (node, dummy, (color_t)suit))
        score -= vul ? 80 : 40;
    }

  score += decl_tricks * 100;
  return score;
}
