/**
 * @file bid_eval.h
 * @brief Hand evaluation and context-aware auction inference.
 */

#ifndef BID_EVAL_H
#define BID_EVAL_H

#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <stdbool.h>

/* ------------------------------------------------------------------ */
/*  Role of a player in the auction                                     */
/* ------------------------------------------------------------------ */

typedef enum
{
  ROLE_OPENER,     /**< Made the first BID_CALL of the auction         */
  ROLE_RESPONDER,  /**< Partner of the opener                          */
  ROLE_OVERCALLER, /**< First caller on their team after opponents open */
  ROLE_ADVANCER,   /**< Partner of the overcaller                      */
} bid_role_t;

/* ------------------------------------------------------------------ */
/*  Hand evaluation result                                              */
/* ------------------------------------------------------------------ */

typedef struct
{
  int hcp;              /**< High-card points (0-37)                 */
  int dist_pts;         /**< Distribution points                     */
  int total_pts;        /**< hcp + dist_pts                          */
  int length[4];        /**< Card count per suit (CLUB..SPADE)       */
  bool balanced;        /**< 4-3-3-3 / 4-4-3-2 / 5-3-3-2           */
  bool has_stopper[4];  /**< Stopper per suit                        */
  color_t longest_suit; /**< Suit with most cards (SPADE on ties)    */
  int longest_length;   /**< Length of that suit                     */
} hand_eval_t;

/* ------------------------------------------------------------------ */
/*  Auction inference result                                            */
/* ------------------------------------------------------------------ */

typedef struct
{
  int min_hcp;          /**< Minimum inferred HCP               */
  int max_hcp;          /**< Maximum inferred HCP               */
  int min_length[4];    /**< Min suit length per suit           */
  int max_length[4];    /**< Max suit length per suit           */
  bool likely_balanced; /**< Player likely has balanced hand    */
  bool has_stopper[4];  /**< Stopper inferred per suit         */
  bid_role_t role;      /**< Inferred role in the auction       */
} bid_inference_t;

/* ------------------------------------------------------------------ */
/*  Public API                                                          */
/* ------------------------------------------------------------------ */

/**
 * bid_eval_suit_hcp - Count HCP for one suit.
 */
int bid_eval_suit_hcp (const suit_bitboard_t suits[4], color_t suit);

/**
 * bid_eval_has_stopper - True if the suit has a stopper given its length.
 */
bool bid_eval_has_stopper (const suit_bitboard_t suits[4], color_t suit,
                           int length);

/**
 * bid_eval_hand - Full evaluation of a player's hand.
 */
hand_eval_t bid_eval_hand (const game_t *state, direction_t player);

/**
 * bid_eval_get_role - Determine the role of `player` in the auction.
 *
 * Reads the full bid history to classify the player as
 * OPENER, RESPONDER, OVERCALLER, or ADVANCER.
 */
bid_role_t bid_eval_get_role (const bid_t *history, int count,
                              direction_t player);

/**
 * bid_eval_infer - Context-aware inference of a player's hand from the
 * complete bid history.
 *
 * Unlike v1, this function:
 *  - reads ALL bids (not just `player`'s) to understand context;
 *  - distinguishes opening bids from responses / overcalls;
 *  - interprets suit raises, NT responses, and takeout doubles correctly.
 */
bid_inference_t bid_eval_infer (const game_t *state, direction_t player);

/**
 * bid_eval_expected_score - Project the declarer score for a hypothetical
 * contract assuming `tricks` tricks are won.
 */
int bid_eval_expected_score (const game_t *state, int level, color_t strain,
                             int tricks);

#endif /* BID_EVAL_H */
