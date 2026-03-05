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

/* =========================================================================
 * Public API
 * ========================================================================= */

bool
bidding_is_valid (const bid_t *history, int count, bid_t new_bid)
{
  (void)history;
  (void)count;
  (void)new_bid;
  /* TODO F37: implement full auction validation rules:
   *  - BID_PASS: always legal.
   *  - BID_CALL: rank (level*5 + strain) must be strictly greater than the
   *              highest BID_CALL already in history.
   *  - BID_DOUBLE: last non-pass bid must be a BID_CALL by the opposing team,
   *                not already doubled or redoubled.
   *  - BID_REDOUBLE: last non-pass bid after the last BID_CALL must be a
   *                  BID_DOUBLE by the opposing team, not already redoubled.
   */
  return false;
}

bool
bidding_is_over (const bid_t *history, int count)
{
  if (count < 4)
    return false;

  /*
   * Auction ends when the last 3 bids are all PASS.
   * This covers both:
   *  - Normal end: BID_CALL then 3 × PASS.
   *  - Passed out: all 4 initial bids are PASS.
   */
  return history[count - 1].type == BID_PASS
         && history[count - 2].type == BID_PASS
         && history[count - 3].type == BID_PASS;
}

contract_t
bidding_get_contract (const bid_t *history, int count)
{
  (void)history;
  (void)count;
  /* TODO F37: implement contract extraction:
   *  - Find the last BID_CALL — determines contract level and strain.
   *  - Check doubled status: scan bids after the last BID_CALL.
   *  - Find the declarer: the first player on the winning team who named
   *    the contract strain (they may not be the last to bid it).
   *  - If no call found → passed_out = true.
   */
  contract_t empty = { 0, NO_TRUMP, NORTH, 0, false };
  return empty;
}
