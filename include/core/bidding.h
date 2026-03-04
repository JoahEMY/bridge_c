/**
 * @file bidding.h
 * @brief Stateless bidding logic for Bridge (F11 / F37).
 *
 * Architecture: bidding.c is a pure calculator — it takes bid history arrays
 * and returns results. It never modifies game_t. game.c is the orchestrator
 * that calls these functions and updates the game state accordingly.
 */

#ifndef CORE_BIDDING_H
#define CORE_BIDDING_H

#include "core/game.h"
#include <stdbool.h>

/**
 * @struct contract_t
 * @brief The final contract resulting from the auction phase.
 */
typedef struct
{
  int         level;      /**< Contract level 1-7 (0 if passed out). */
  color_t     strain;     /**< Trump suit or NO_TRUMP. */
  direction_t declarer;   /**< First player on the winning team to name strain. */
  int         doubled;    /**< 0=Normal, 1=Doubled (X), 2=Redoubled (XX). */
  bool        passed_out; /**< True if all 4 initial bids were PASS. */
} contract_t;

/**
 * @brief Check whether a new bid is legal given the current auction history.
 *
 * Rules enforced:
 *  - BID_PASS: always legal.
 *  - BID_CALL: rank (level*5 + strain) must be strictly greater than the
 *              highest BID_CALL already in history.
 *  - BID_DOUBLE: last non-pass bid must be a BID_CALL by the opposing team,
 *                not already doubled or redoubled.
 *  - BID_REDOUBLE: last non-pass bid after the last BID_CALL must be a
 *                  BID_DOUBLE by the opposing team, not already redoubled.
 *
 * @param history  Array of bids made so far.
 * @param count    Number of bids in history.
 * @param new_bid  The bid to validate.
 * @return true if the bid is legal, false otherwise.
 */
bool bidding_is_valid (const bid_t *history, int count, bid_t new_bid);

/**
 * @brief Check whether the auction is over.
 *
 * The auction ends when the last three bids are all PASS (covering both the
 * normal 3-pass-after-contract case and the 4-initial-passes passed-out case).
 *
 * @param history  Array of bids made so far.
 * @param count    Number of bids in history.
 * @return true if the auction is over.
 */
bool bidding_is_over (const bid_t *history, int count);

/**
 * @brief Extract the final contract from a completed auction.
 *
 * Finds the last BID_CALL, determines if it was doubled/redoubled, and
 * identifies the declarer (first player on the winning team to name the strain).
 *
 * @param history  Array of bids (auction must be over).
 * @param count    Number of bids in history.
 * @return Filled contract_t. If passed out, contract.passed_out == true.
 */
contract_t bidding_get_contract (const bid_t *history, int count);

#endif /* CORE_BIDDING_H */
