/**
 * @file bidding.c
 * @brief Stateless bidding logic for Bridge (F11 / F37).
 *
 * This module is a pure calculator. It takes bid history arrays and returns
 * results. It never modifies game_t directly. game.c is the orchestrator.
 */

#include "core/bidding.h"
#include "core/game.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* =========================================================================
 * Public API
 * ========================================================================= */

bool
bidding_is_valid (const bid_t *history, int count, bid_t new_bid)
{
  /* BID_PASS: always legal. */
  if (new_bid.type == BID_PASS)
    return true;
  /* Walk back to find the last non-PASS bid and the last BID_CALL. */
  const bid_t *last_call = NULL;   /* most recent BID_CALL */
  const bid_t *last_active = NULL; /* most recent non-PASS bid */
  for (int i = count - 1; i >= 0; i--)
    {
      if (history[i].type != BID_PASS)
        {
          if (!last_active)
            last_active = &history[i];
          if (history[i].type == BID_CALL && !last_call)
            {
              last_call = &history[i];
              break; /* both pointers are set, stop early */
            }
        }
    }
  /* Determine the team of the current bidder.
   * NS = NORTH(0), SOUTH(2)  ->  team 0
   * EW = EAST(1),  WEST(3)   ->  team 1  */
  int bidder_team = (int)new_bid.bidder % 2;
  switch (new_bid.type)
    {
    case BID_CALL:
      {
        if (new_bid.level < 1 || new_bid.level > 7)
          return false;

        if (last_call)
          {
            /* Rank = level*5 + strain (CLUB=0 ... NO_TRUMP=4). */
            int new_rank = new_bid.level * 5 + (int)new_bid.strain;
            int old_rank = last_call->level * 5 + (int)last_call->strain;
            return new_rank > old_rank;
          }
        return true; /* first call of the auction */
      }

    case BID_DOUBLE:
      {
        /* The last non-pass bid must be a BID_CALL from the opposing team. */
        if (!last_active || last_active->type != BID_CALL)
          return false;

        int caller_team = (int)last_active->bidder % 2;
        return caller_team != bidder_team;
      }

    case BID_REDOUBLE:
      {
        /* The last non-pass bid must be a BID_DOUBLE from the opposing team.
         */
        if (!last_active || last_active->type != BID_DOUBLE)
          return false;

        int doubler_team = (int)last_active->bidder % 2;
        return doubler_team != bidder_team;
      }

    default:
      return false;
    }
}

bool
bidding_is_over (const bid_t *history, int count)
{
  if (count < 4)
    return false;

  /*
   * Auction ends when the last 3 bids are all PASS.
   * This covers both:
   *  - Normal end: BID_CALL then 3 x PASS.
   *  - Passed out: all 4 initial bids are PASS.
   */
  return history[count - 1].type == BID_PASS
         && history[count - 2].type == BID_PASS
         && history[count - 3].type == BID_PASS;
}

contract_t
bidding_get_contract (const bid_t *history, int count)
{
  contract_t result = { 0, NO_TRUMP, NORTH, 0, false };

  /* Find the last BID_CALL and its index. */
  int last_call_idx = -1;
  const bid_t *last_call = NULL;
  for (int i = count - 1; i >= 0; i--)
    {
      if (history[i].type == BID_CALL)
        {
          last_call_idx = i;
          last_call = &history[i];
          break;
        }
    }

  /* No BID_CALL found: the auction was passed out. */
  if (!last_call)
    {
      result.passed_out = true;
      return result;
    }

  result.level = last_call->level;
  result.strain = last_call->strain;

  /* Winning team: same team as the player who made the last BID_CALL.
   * NS = NORTH(0), SOUTH(2)  ->  team 0
   * EW = EAST(1),  WEST(3)   ->  team 1  */
  int winning_team = (int)last_call->bidder % 2;

  /* Declarer: first player on the winning team who named this strain. */
  for (int i = 0; i <= last_call_idx; i++)
    {
      if (history[i].type == BID_CALL && history[i].strain == result.strain
          && (int)history[i].bidder % 2 == winning_team)
        {
          result.declarer = history[i].bidder;
          break;
        }
    }

  /* Doubled status: scan bids after the last BID_CALL.
   * The last DOUBLE or REDOUBLE wins (a new BID_CALL resets to 0,
   * but there can be no BID_CALL after the last one here). */
  for (int i = last_call_idx + 1; i < count; i++)
    {
      if (history[i].type == BID_DOUBLE)
        result.doubled = 1;
      else if (history[i].type == BID_REDOUBLE)
        result.doubled = 2;
    }

  return result;
}
