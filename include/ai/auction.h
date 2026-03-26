/**
 * @file auction.h
 * @brief AI auction orchestrator for the Bridge AI module (F37).
 *
 * Provides a single entry point ai_select_bid() that selects the best
 * bid for the current player during the auction phase (PHASE_BIDDING).
 *
 * Responsibilities:
 *  1. Determine which AI personality applies to the current player
 *     (from state->settings.ai_expecti_scoring or AI_AUTO selection).
 *  2. Evaluate the current player's hand via bid_eval_hand().
 *  3. Delegate to the matching bid_strategy_* function.
 *  4. Validate the returned bid with bidding_is_valid() as a safety net.
 *  5. Fall back to BID_PASS if the chosen bid is somehow illegal.
 *
 * This module does NOT call game_add_bid(). The caller (typically the
 * game loop in main.c or the CLI shell) is responsible for submitting
 * the returned bid_t to the game engine.
 *
 * Architecture note: auction.h is intentionally thin. All evaluation
 * logic lives in bid_eval.h and all strategy logic lives in
 * bid_strategy.h. This file is the glue layer only.
 *
 * @see bid_eval.h      Hand evaluation and auction inference.
 * @see bid_strategy.h  Per-personality bidding strategies.
 * @see core/bidding.h  bidding_is_valid(), bidding_is_over(),
 *                      bidding_get_contract()
 * @see core/game.h     game_add_bid(), bid_t, game_t
 * @see ai/ai.h         ai_select_bid() re-exported from here
 */

#ifndef BRIDGE_AI_AUCTION_H
#define BRIDGE_AI_AUCTION_H

#include "ai/heuristics/heuristic.h"
#include "core/game.h"

/* ------------------------------------------------------------------ */
/*  Main entry point                                                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Select the best bid for the current player during the auction.
 *
 * Dispatches to the appropriate bidding strategy based on the AI
 * personality resolved for the current player:
 *  - AI_OPPORTUNIST → bid_strategy_opportunist()
 *  - AI_DEFENSIVE   → bid_strategy_defensive()
 *  - AI_STRATEGIST  → bid_strategy_strategist()
 *  - AI_AUTO        → resolved by select_heuristic() first
 *
 * The heuristic type is read from state->settings.ai_expecti_scoring.
 * If the field is NULL or empty, AI_AUTO is used and select_heuristic()
 * picks the most appropriate personality based on vulnerability and
 * cumulative scores.
 *
 * The returned bid is validated with bidding_is_valid() before being
 * returned. If validation fails (should not happen in normal play),
 * BID_PASS is returned as a safe fallback.
 *
 * @param state   Current game state (must be PHASE_BIDDING).
 * @param scores  Cumulative Chicago scores indexed by direction_t [0..3].
 *                Required for sacrifice decisions and AI_AUTO selection.
 * @return        A legal bid_t ready to submit via game_add_bid().
 *
 * @pre  state->phase == PHASE_BIDDING
 * @pre  !bidding_is_over(state->bids, state->bid_count)
 * @post bidding_is_valid(state->bids, state->bid_count, returned_bid)
 *
 * @see bid_strategy_opportunist()
 * @see bid_strategy_defensive()
 * @see bid_strategy_strategist()
 * @see select_heuristic()
 * @see bidding_is_valid()
 */
bid_t auction_select_bid (const game_t *state, const int scores[4]);

/* ------------------------------------------------------------------ */
/*  Vulnerability helper                                                */
/* ------------------------------------------------------------------ */

/**
 * @brief Check whether a given direction is vulnerable in this deal.
 *
 * Uses state->vulnerability (vulnerability_t from type.h):
 *  - VULN_NONE → nobody vulnerable.
 *  - VULN_NS   → NORTH and SOUTH vulnerable.
 *  - VULN_EW   → EAST and WEST vulnerable.
 *  - VULN_ALL  → everyone vulnerable.
 *
 * @param state   Game state.
 * @param player  Direction to check.
 * @return        true if player is vulnerable.
 *
 * @note This helper is also used by bid_strategy.c and heuristic.c.
 *       Declared here to avoid duplication; included wherever needed.
 */
bool auction_is_vulnerable (const game_t *state, direction_t player);

#endif /* BRIDGE_AI_AUCTION_H */
