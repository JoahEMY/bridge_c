/**
 * @file auction.c
 * @brief AI auction orchestrator: resolves personality and selects bid (F37).
 */

#include "ai/auction.h"
#include "ai/bid_eval.h"
#include "ai/bid_strategy.h"
#include "ai/heuristic.h"
#include "core/bidding.h"
#include "core/game.h"
#include "core/type.h"

/* ------------------------------------------------------------------ */
/*  Vulnerability helper                                                */
/* ------------------------------------------------------------------ */

bool
auction_is_vulnerable (const game_t *state, direction_t player)
{
  bool is_ns = (player == NORTH || player == SOUTH);

  switch (state->vulnerability)
    {
    case VULN_NONE:
      return false;
    case VULN_NS:
      return is_ns;
    case VULN_EW:
      return !is_ns;
    case VULN_ALL:
      return true;
    default:
      return false;
    }
}

/* ------------------------------------------------------------------ */
/*  Main entry point                                                    */
/* ------------------------------------------------------------------ */

bid_t
auction_select_bid (const game_t *state, const int scores[4])
{
  direction_t player = state->current_player;

  /* Resolve heuristic type from settings string */
  ai_heuristic_type_t type
      = heuristic_from_string (state->settings.ai_expecti_scoring);

  /* AI_AUTO: resolve from game_t directly (no ai_view_t in auction) */
  if (type == AI_AUTO)
    {
      direction_t declarer = state->current_player;
      direction_t partner = get_partner (declarer);
      bool vul = auction_is_vulnerable (state, declarer);

      if (vul)
        type = AI_DEFENSIVE;
      else if (state->vulnerability == VULN_ALL)
        {
          int ours = scores[declarer] + scores[partner];
          int theirs = scores[(declarer + 1) % 4] + scores[(declarer + 3) % 4];
          type = (ours < theirs) ? AI_OPPORTUNIST : AI_DEFENSIVE;
        }
      else
        type = AI_STRATEGIST;
    }

  /* Evaluate the current player's hand */
  hand_eval_t eval = bid_eval_hand (state, player);

  /* Dispatch to the matching bidding strategy */
  bid_t result;

  switch (type)
    {
    case AI_OPPORTUNIST:
      result = bid_strategy_opportunist (state, &eval, scores);
      break;

    case AI_DEFENSIVE:
      result = bid_strategy_defensive (state, &eval, scores);
      break;

    case AI_STRATEGIST:
      result = bid_strategy_strategist (state, &eval, scores);
      break;

    default:
      /* Fallback: pass */
      result = (bid_t){ player, BID_PASS, 0, CLUB };
      break;
    }

  /* Safety net: validate the chosen bid */
  result.bidder = player;
  if (!bidding_is_valid (state->bids, state->bid_count, result))
    result = (bid_t){ player, BID_PASS, 0, CLUB };

  return result;
}
