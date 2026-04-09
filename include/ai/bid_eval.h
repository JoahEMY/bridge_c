/**
 * @file bid_eval.h
 * @brief Hand evaluation and auction inference for the AI bidding module.
 *
 * Provides two families of functions:
 *
 *  1. Hand evaluation: analyse a player's hand_t (bitboard representation)
 *     to extract HCP, suit lengths, distribution points, and shape
 *     descriptors used by the bidding strategies.
 *
 *  2. Bid inference: derive constraints on an opponent's hand from the
 *     bids they have made so far (auction history from game_t.bids).
 *
 * All functions are pure (no side effects on game_t). They operate on
 * the existing card.h / game.h types directly: hand_t, card_t,
 * suit_bitboard_t, color_t, direction_t, bid_t.
 *
 * @see core/card.h    hand_t, suit_bitboard_t
 * @see core/game.h    game_t, bid_t, score_result_t
 * @see core/type.h    color_t, direction_t, vulnerability_t
 * @see bid_strategy.h Uses hand_eval_t to decide which bid to make.
 */

#ifndef BRIDGE_AI_BID_EVAL_H
#define BRIDGE_AI_BID_EVAL_H

#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <stdbool.h>

/* ------------------------------------------------------------------ */
/*  Hand evaluation                                                     */
/* ------------------------------------------------------------------ */

/**
 * @brief Full evaluation of a player's hand for bidding purposes.
 *
 * Computed once per bidding turn and passed to the strategy functions.
 * Uses the hand_t bitboard representation from card.h.
 */
typedef struct hand_eval
{
  /* --- Point count --- */
  int hcp;       /**< High-card points: A=4 K=3 Q=2 J=1. */
  int dist_pts;  /**< Distribution points: void=3 singleton=2
                      doubleton=1. Added to hcp for total_pts. */
  int total_pts; /**< hcp + dist_pts. */

  /* --- Suit lengths --- */
  int length[4]; /**< Number of cards per suit, indexed by color_t
                      (CLUB=0 DIAMOND=1 HEART=2 SPADE=3). */

  /* --- Shape descriptors --- */
  int longest_suit;   /**< color_t of the longest suit (SPADE preferred
                           on ties due to higher rank). */
  int longest_length; /**< Length of the longest suit. */
  bool balanced;      /**< True for 4-3-3-3, 4-4-3-2, 5-3-3-2 shapes. */

  /* --- Stopper flags --- */
  bool has_stopper[4]; /**< True if the suit contains a stopper
                            (A, Kx, Qxx, Jxxx or better). */
} hand_eval_t;

/**
 * @brief Evaluate a player's hand for bidding.
 *
 * Reads the hand_t bitboard from state->player_list[player].hand and
 * fills all fields of hand_eval_t.
 *
 * @param state   Game state (used for player hand access).
 * @param player  Direction of the player to evaluate.
 * @return        Filled hand_eval_t.
 *
 * @note Does not require PHASE_BIDDING; can be called at any phase.
 */
hand_eval_t bid_eval_hand (const game_t *state, direction_t player);

/**
 * @brief Count the HCP in a single suit using the hand bitboard.
 *
 * @param suits  Bitboard array indexed by color_t.
 * @param suit   Suit to count (color_t, not NO_TRUMP).
 * @return       HCP in the suit (0–10).
 */
int bid_eval_suit_hcp (const suit_bitboard_t suits[4], color_t suit);

/**
 * @brief Check whether a suit contains a stopper.
 *
 * A stopper is defined as: Ace, King+another card, Queen+two others,
 * or Jack+three others (standard bridge stopper hierarchy).
 *
 * @param suits   Bitboard array indexed by color_t.
 * @param suit    Suit to check.
 * @param length  Number of cards in the suit (from hand_eval_t.length).
 * @return        true if the suit contains at least one stopper.
 */
bool bid_eval_has_stopper (const suit_bitboard_t suits[4], color_t suit,
                           int length);

/* ------------------------------------------------------------------ */
/*  Auction inference                                                   */
/* ------------------------------------------------------------------ */

/**
 * @brief Constraints inferred about a player's hand from their bids.
 *
 * Derived by scanning the bid history in game_t.bids. All fields are
 * ranges (min/max); unknown values are set to 0/37 and 0/13 respectively.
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
 * Scans state->bids[0..state->bid_count] filtering bids made by
 * @p player and applies standard bridge inference rules:
 *  - BID_PASS          → max_hcp = 12 (opening pass).
 *  - 1NT               → 15–17 HCP, balanced.
 *  - 2NT               → 20–21 HCP, balanced.
 *  - 1-level suit call → ≥12 HCP, ≥4 cards in strain.
 *  - 2-level suit call → ≥10 HCP, ≥6 cards (weak two) or ≥16 (strong).
 *  - 3-level suit call → ≥6 HCP, ≥7 cards (preempt).
 *  - BID_DOUBLE        → ≥12 HCP, takeout shape.
 *
 * @param state   Game state with bid history.
 * @param player  Direction of the player to infer about.
 * @return        bid_inference_t with estimated hand constraints.
 */
bid_inference_t bid_eval_infer (const game_t *state, direction_t player);

/* ------------------------------------------------------------------ */
/*  Combined scoring helper                                             */
/* ------------------------------------------------------------------ */

/**
 * @brief Estimate the expected Chicago score for a potential contract.
 *
 * Uses game_calculate_score() logic on a hypothetical contract
 * (level + strain) given the current vulnerability. Does not modify
 * the game state.
 *
 * @param state    Game state (for vulnerability).
 * @param level    Contract level (1–7).
 * @param strain   Trump suit or NO_TRUMP.
 * @param tricks   Expected tricks to be made.
 * @return         Expected declarer_total score (may be negative).
 *
 * @see game_calculate_score()
 */
int bid_eval_expected_score (const game_t *state, int level, color_t strain,
                             int tricks);

#endif /* BRIDGE_AI_BID_EVAL_H */
