/**
 * @file ai.h
 * @brief Public interface for the Bridge AI module (F29–F37).
 *
 * Single entry point for all AI functionality. The game loop only needs
 * to include this file; all internal headers are hidden behind it.
 *
 * Two functions are exposed:
 *  - ai_select_card() : pick the best card to play (PHASE_PLAY, F30–F36).
 *  - ai_select_bid()  : pick the best bid to make (PHASE_BIDDING, F37).
 *
 * Both functions read their configuration from state->settings (settings_t
 * defined in core/game.h):
 *  - settings.ai_mode            : AI_RANDOM / AI_EXPECTIMINIMAX / AI_PIMC
 *  - settings.ai_expecti_scoring : "opportunist" / "defensive" / "strategist"
 *  - settings.ai_expecti_depth   : search depth (F32, default 10)
 *  - settings.ai_time            : time budget in seconds (F29, default 5)
 *  - settings.ai_pimc_samples    : PIMC sample count (F35, default 100)
 *
 * The @p scores parameter carries the cumulative Chicago scores for the
 * four players (indexed by direction_t). It drives the automatic heuristic
 * selector (AI_AUTO) and the sacrifice logic in the bidding strategies.
 *
 * @see core/game.h    game_t, settings_t, bid_t, card_t
 * @see core/type.h    ai_mode_t, direction_t, vulnerability_t
 */

#ifndef BRIDGE_AI_H
#define BRIDGE_AI_H

#include "../core/game.h"
#include "../core/type.h"

/* ------------------------------------------------------------------ */
/*  Card selection — play phase (F30–F36)                               */
/* ------------------------------------------------------------------ */

/**
 * @brief Select the best card to play for the current AI player.
 *
 * Dispatches to the appropriate search algorithm based on
 * state->settings.ai_mode:
 *
 *  - AI_RANDOM         : return a random legal card.
 *  - AI_EXPECTIMINIMAX : run iterative-deepening ExpectiMinimax over
 *                        N_WORLDS determinised worlds (F30 / F33 / F34).
 *  - AI_PIMC           : run Perfect Information Monte Carlo with
 *                        settings.ai_pimc_samples worlds (F35).
 *
 * The heuristic function used inside the search is determined by
 * state->settings.ai_expecti_scoring (converted via heuristic_from_string).
 * If the field is NULL or empty, AI_AUTO is used and select_heuristic()
 * picks the most appropriate personality based on vulnerability and scores.
 *
 * The search is bounded by state->settings.ai_time seconds (F29).
 * If the time budget expires before the search completes, the best card
 * found so far is returned (anytime behaviour).
 *
 * @param state   Current game state. Must be in PHASE_PLAY.
 *                The current player (state->current_player) must be an AI
 *                (player_list[current_player].is_ai == true).
 * @param scores  Cumulative Chicago scores indexed by direction_t [0..3].
 *                Used for automatic heuristic selection (AI_AUTO).
 * @return        Card to play. Returns a card with id == -1 on error
 *                or if no legal move exists.
 *
 * @pre  state->phase == PHASE_PLAY
 * @pre  state->player_list[state->current_player].is_ai == true
 * @post game_is_legal_move(state, state->current_player, returned_card)
 *
 * @see ai_select_bid()
 * @see heuristic_from_string()
 * @see select_heuristic()
 */
card_t ai_select_card (const game_t *state, const int scores[4]);

/* ------------------------------------------------------------------ */
/*  Bid selection — auction phase (F37)                                 */
/* ------------------------------------------------------------------ */

/**
 * @brief Select the best bid for the current AI player during the auction.
 *
 * Evaluates the current player's hand and delegates to the matching
 * bidding strategy (opportunist / defensive / strategist) determined
 * by state->settings.ai_expecti_scoring or AI_AUTO.
 *
 * The returned bid is guaranteed to be legal:
 *  bidding_is_valid(state->bids, state->bid_count, returned_bid) == true.
 * BID_PASS is returned as a safe fallback if no preferred bid is legal.
 *
 * @param state   Current game state. Must be in PHASE_BIDDING.
 * @param scores  Cumulative Chicago scores indexed by direction_t [0..3].
 *                Used for sacrifice decisions and AI_AUTO selection.
 * @return        A legal bid_t ready to submit via game_add_bid().
 *
 * @pre  state->phase == PHASE_BIDDING
 * @pre  state->player_list[state->current_player].is_ai == true
 * @post bidding_is_valid(state->bids, state->bid_count, returned_bid)
 *
 * @see ai_select_card()
 * @see game_add_bid()
 * @see bidding_is_valid()
 */
bid_t ai_select_bid (const game_t *state, const int scores[4]);

#endif /* BRIDGE_AI_H */