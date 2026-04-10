/**
 * @file bid_eval.h
 * @brief Hand evaluation and auction inference for the AI bidding module.
 *
 * Provides two families of functions designed to handle the partial
 * information nature of the game and satisfy the project requirements:
 *
 * 1. Hand evaluation: analyze a player's hand_t to extract HCP, suit lengths,
 * and shape descriptors. This fulfills the need for state evaluation functions
 * required by the search algorithms (Requirement F31).
 *
 * 2. Bid inference: derive constraints on an opponent's hand from the bids
 * they have made so far. This is critical for generating valid hidden card
 * distributions used in Simple Determinization (Requirement F34), Perfect
 * Information Monte Carlo (Requirement F35), and Information Set MCTS
 * (Requirement F36).
 *
 * Together, these systems allow the AI to decide which contract to aim for and
 * how to react to other players' bids (Requirement F37).
 *
 * @see core/card.h    hand_t, suit_bitboard_t
 * @see core/game.h    game_t, bid_t, score_result_t
 */

#ifndef BRIDGE_AI_BID_EVAL_H
#define BRIDGE_AI_BID_EVAL_H

#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <stdbool.h>

/* ------------------------------------------------------------------ */
/* Hand evaluation                                                   */
/* ------------------------------------------------------------------ */

/**
 * @struct hand_eval
 * @brief Full evaluation of a player's hand for bidding purposes.
 *
 * @note Relates to Requirement F31 (Evaluation functions) and F37 (Bidding
 * management).
 *
 * Computed once per bidding turn and passed to the strategy functions.
 * Uses the hand_t bitboard representation from card.h.
 */
typedef struct hand_eval
{
  /* --- Point count --- */
  int hcp;       /**< High-card points: A=4, K=3, Q=2, J=1. */
  int dist_pts;  /**< Distribution points: void=3, singleton=2, doubleton=1. */
  int total_pts; /**< Total points (hcp + dist_pts). */

  /* --- Suit lengths --- */
  int length[4]; /**< Number of cards per suit, indexed by color_t (C=0, D=1,
                    H=2, S=3). */

  /* --- Shape descriptors --- */
  int longest_suit;   /**< color_t of the longest suit. */
  int longest_length; /**< Length of the longest suit. */
  bool balanced;      /**< True for 4-3-3-3, 4-4-3-2, 5-3-3-2 shapes. */

  /* --- Stopper flags --- */
  bool has_stopper[4]; /**< True if the suit contains a stopper. */
} hand_eval_t;

/**
 * @brief Evaluate a player's hand for bidding.
 *
 * @note Fulfills core evaluation logic for Requirement F31.
 *
 * @param state  Pointer to the game state.
 * @param player Direction of the player to evaluate.
 * @return       A populated hand_eval_t structure.
 */
hand_eval_t bid_eval_hand (const game_t *state, direction_t player);

/**
 * @brief Count the High-Card Points (HCP) in a single suit.
 *
 * @param suits  Bitboard array indexed by color_t.
 * @param suit   Suit to count.
 * @return       HCP in the specified suit (range: 0–10).
 */
int bid_eval_suit_hcp (const suit_bitboard_t suits[4], color_t suit);

/**
 * @brief Check whether a suit contains a stopper.
 *
 * @param suits  Bitboard array indexed by color_t.
 * @param suit   Suit to check.
 * @param length Number of cards in the suit.
 * @return       true if the suit contains at least one stopper, false
 * otherwise.
 */
bool bid_eval_has_stopper (const suit_bitboard_t suits[4], color_t suit,
                           int length);

/* ------------------------------------------------------------------ */
/* Auction inference                                                 */
/* ------------------------------------------------------------------ */

/**
 * @struct bid_inference
 * @brief Constraints inferred about a player's hand from their bids.
 *
 * @note Directly supports Requirements F34, F35, and F36 by providing
 * the logical boundaries needed to generate compatible hidden card
 * distributions (Information Sets).
 */
typedef struct bid_inference
{
  int min_hcp;          /**< Minimum estimated HCP. */
  int max_hcp;          /**< Maximum estimated HCP. */
  int min_length[4];    /**< Minimum estimated length per suit (color_t). */
  int max_length[4];    /**< Maximum estimated length per suit (color_t). */
  bool likely_balanced; /**< True if the bids suggest a balanced hand. */
} bid_inference_t;

/**
 * @brief Infer hand constraints for a player from their bid history.
 *
 * @note Implements logic for Requirement F37 (Bidding management) by
 * understanding partners and opponents based on standard bridge inference
 * rules.
 *
 * Scans state->bids[0..state->bid_count] filtering bids made by @p player.
 *
 * @param state  Pointer to the game state with bid history.
 * @param player Direction of the player to infer about.
 * @return       A bid_inference_t structure containing estimated hand
 * constraints.
 */
bid_inference_t bid_eval_infer (const game_t *state, direction_t player);

/* ------------------------------------------------------------------ */
/* Combined scoring helper                                           */
/* ------------------------------------------------------------------ */

/**
 * @brief Estimate the expected score for a potential contract.
 *
 * @note Serves as a terminal state evaluation function for AI search
 * algorithms (Requirement F30, F31) to determine the expected value of a
 * bidding branch.
 *
 * Uses game_calculate_score() logic on a hypothetical contract given the
 * current vulnerability. Does not modify the game state.
 *
 * @param state  Pointer to the game state (used for vulnerability context).
 * @param level  Contract level (1–7).
 * @param strain Trump suit or NO_TRUMP.
 * @param tricks Expected tricks to be made.
 * @return       Expected declarer_total score (may be negative).
 */
int bid_eval_expected_score (const game_t *state, int level, color_t strain,
                             int tricks);

#endif /* BRIDGE_AI_BID_EVAL_H */