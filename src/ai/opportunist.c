/**
 * @file opportunist.c
 * @brief Opportunist heuristic on sim_node_t (F31).
 */

#include "ai/opportunist.h"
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

int
heuristic_opportunist (const sim_node_t *node, const search_context_t *ctx)
{
  direction_t declarer = ctx->declarer;
  direction_t dummy = get_partner (declarer);
  bool vul = (ctx->vulnerability == VULN_ALL)
             || (ctx->vulnerability == VULN_NS
                 && (declarer == NORTH || declarer == SOUTH))
             || (ctx->vulnerability == VULN_EW
                 && (declarer == EAST || declarer == WEST));

  int tricks_won = node->tricks_ns + node->tricks_ew;
  int decl_tricks = (declarer == NORTH || declarer == SOUTH) ? node->tricks_ns
                                                             : node->tricks_ew;

  int sure = 0;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      sure += sure_tricks_in_suit (node, declarer, (color_t)suit);
      sure += sure_tricks_in_suit (node, dummy, (color_t)suit);
    }

  int projected = decl_tricks + sure;
  int tricks_needed = 6 + ctx->contract_level;
  int score = 0;

  score += decl_tricks * 150;
  score += sure * 100;

  /* Game bonus */
  bool is_game = (ctx->trump == NO_TRUMP && ctx->contract_level >= 3)
                 || (ctx->trump >= HEART && ctx->contract_level >= 4)
                 || (ctx->trump < HEART && ctx->contract_level >= 5);

  if (projected >= tricks_needed && is_game)
    score += vul ? 500 : 300;

  /* Slam bonus */
  if (projected >= 13)
    score += vul ? 1500 : 1000;
  else if (projected >= 12)
    score += vul ? 750 : 500;

  /* Overtricks */
  int over = projected - tricks_needed;
  if (over > 0)
    {
      int pts = (ctx->trump == HEART || ctx->trump == SPADE
                 || ctx->trump == NO_TRUMP)
                    ? 30
                    : 20;
      score += over * pts;
    }

  /* Light downside penalty */
  int shortfall = tricks_needed - projected;
  if (shortfall > 0)
    score -= shortfall * 20;

  return score;
}
