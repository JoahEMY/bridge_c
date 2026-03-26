/**
 * @file bid_strategy.h
 * @brief Bidding strategies for each AI personality (F37).
 *
 * Defines one bidding function per AI personality. Each function takes
 * the current game state, the pre-computed hand evaluation, and the
 * legal bids array, and returns the bid_t to submit via game_add_bid().
 *
 * The three strategies mirror the three play heuristics:
 *
 *  - Opportunist : aggressive bidder. Opens light, jumps to game with
 *                  13+ points, explores slam with 19+. Does not hesitate
 *                  to sacrifice non-vulnerable against a vulnerable game.
 *
 *  - Defensive   : conservative bidder. Requires full values before
 *                  opening, never overbids, passes rather than guessing.
 *                  Vulnerable penalties drive all decisions.
 *
 *  - Strategist  : positional bidder. Uses preempts to disrupt opponents,
 *                  sacrifices when mathematically profitable (Chicago
 *                  score comparison), competes for part-scores.
 *
 * All three functions are pure: they do not modify game_t and do not
 * call game_add_bid(). The caller (auction.c) is responsible for
 * submitting the returned bid.
 *
 * @see bid_eval.h     hand_eval_t and bid_inference_t
 * @see auction.h      Orchestrates the full bidding sequence
 * @see core/bidding.h bidding_is_valid() for legality checks
 * @see core/game.h    game_add_bid()
 */

#ifndef BRIDGE_AI_BID_STRATEGY_H
#define BRIDGE_AI_BID_STRATEGY_H

#include "../core/game.h"
#include "../core/type.h"
#include "bid_eval.h"

/* ------------------------------------------------------------------ */
/*  Shared helper                                                       */
/* ------------------------------------------------------------------ */

/**
 * @brief Find the lowest legal bid matching a level and strain.
 *
 * Scans the legal bid list for a BID_CALL with the given level and
 * strain. If the exact bid is not legal (already below the current
 * contract), returns a BID_PASS as a fallback.
 *
 * @param state   Game state (for bidding_is_valid checks).
 * @param level   Desired contract level (1–7).
 * @param strain  Desired trump suit or NO_TRUMP.
 * @return        A legal bid_t (BID_CALL or BID_PASS fallback).
 *
 * @see bidding_is_valid()
 */
bid_t bid_strategy_find (const game_t *state, int level, color_t strain);

/**
 * @brief Return the lowest legal non-pass bid available.
 *
 * Used as a last resort when no preferred bid is legal.
 *
 * @param state  Game state.
 * @return       Lowest legal BID_CALL, or BID_PASS if none exists.
 */
bid_t bid_strategy_lowest_legal (const game_t *state);

/* ------------------------------------------------------------------ */
/*  Opportunist strategy                                                */
/* ------------------------------------------------------------------ */

/**
 * @brief Select a bid using the opportunist strategy.
 *
 * Bidding logic (in order of priority):
 *  1. 19+ total points and fit → explore slam (level 4 Blackwood or
 *     direct 6-level).
 *  2. 13+ points, balanced     → open / respond 1NT or 3NT.
 *  3. 13+ points, unbalanced   → open 1-level in longest suit, jump
 *     to game (4♥/4♠/3NT) with 16+.
 *  4. Non-vulnerable vs vulnerable opponents, 6-card suit → sacrifice
 *     at 4-level or 5-level if opponents are at game.
 *  5. Otherwise                → BID_PASS.
 *
 * @param state   Game state (PHASE_BIDDING).
 * @param eval    Pre-computed hand evaluation for current player.
 * @param scores  Cumulative Chicago scores [0..3] (for sacrifice logic).
 * @return        Bid to submit.
 *
 * @see bid_eval_hand()
 * @see bid_strategy_find()
 */
bid_t bid_strategy_opportunist (const game_t *state, const hand_eval_t *eval,
                                const int scores[4]);

/* ------------------------------------------------------------------ */
/*  Defensive strategy                                                  */
/* ------------------------------------------------------------------ */

/**
 * @brief Select a bid using the defensive strategy.
 *
 * Bidding logic (in order of priority):
 *  1. Vulnerable and < 14 HCP  → BID_PASS unconditionally.
 *  2. 14–17 HCP, balanced      → open 1NT (or respond 2NT/3NT).
 *  3. 17+ HCP, unbalanced      → open 1-level in longest suit,
 *     game only with 17+ and confirmed fit.
 *  4. Never bid past 3NT or 4♥/4♠ without 17+ combined points.
 *  5. Never sacrifice (penalty risk too high).
 *
 * @param state   Game state (PHASE_BIDDING).
 * @param eval    Pre-computed hand evaluation for current player.
 * @param scores  Cumulative Chicago scores [0..3] (unused, present for
 *                uniform interface).
 * @return        Bid to submit.
 *
 * @see bid_eval_hand()
 * @see bid_strategy_find()
 */
bid_t bid_strategy_defensive (const game_t *state, const hand_eval_t *eval,
                              const int scores[4]);

/* ------------------------------------------------------------------ */
/*  Strategist strategy                                                 */
/* ------------------------------------------------------------------ */

/**
 * @brief Select a bid using the strategist strategy.
 *
 * Bidding logic (in order of priority):
 *  1. 7-card suit and ≤10 HCP  → preempt at 3-level to disrupt.
 *  2. Non-vulnerable, opponent at game, 6-card suit → sacrifice if
 *     the expected penalty is lower than the opponent's game score
 *     (uses bid_eval_expected_score for comparison).
 *  3. Part-score competition: bid one level above opponent with 10+ HCP
 *     and a 5-card fit.
 *  4. 12+ HCP                  → open 1-level in longest suit.
 *  5. Otherwise                → BID_PASS.
 *
 * @param state   Game state (PHASE_BIDDING).
 * @param eval    Pre-computed hand evaluation for current player.
 * @param scores  Cumulative Chicago scores [0..3] (used for sacrifice
 *                profitability calculation).
 * @return        Bid to submit.
 *
 * @see bid_eval_hand()
 * @see bid_eval_expected_score()
 * @see bid_strategy_find()
 */
bid_t bid_strategy_strategist (const game_t *state, const hand_eval_t *eval,
                               const int scores[4]);

#endif /* BRIDGE_AI_BID_STRATEGY_H */
