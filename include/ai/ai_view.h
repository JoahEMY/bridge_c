/**
 * @file ai_view.h
 * @brief AI-visible game state (F29-F36).
 *
 * @details Provides four structs for AI consumption:
 *
 * - ai_view_t        : full root snapshot built once from game_t before
 *                      search. Contains played_tricks for deriving
 *                      known_void/unseen_cards. Entry point for all algos.
 *
 * - ai_node_t        : lightweight copy for ExpectiMinimax / ISMCTS tree
 *                      nodes. Omits played_tricks; keeps known_void and
 *                      unseen_cards for imperfect-information reasoning.
 *
 * - search_context_t : constants that never change during a simulation
 *                      (trump, contract level, declarer, vulnerability).
 *                      Passed by pointer to recursive functions to avoid
 *                      redundant copies.
 *
 * - sim_node_t       : minimal node for the perfect-information minimax
 *                      run inside each PIMC sample. All four hands are
 *                      known; uncertainty has been resolved by the sampler.
 *
 * Algorithms must never access game_t directly to avoid reading hidden
 * information ok Mathieu?
 */

#ifndef AI_VIEW_H
#define AI_VIEW_H

#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <stdbool.h>

/**
 * @struct ai_view_t
 * @brief Full root snapshot of the game state, built once before search.
 *
 * Used to initialise the search and derive ai_node_t. Not copied into tree
 * nodes.
 */
typedef struct ai_view
{
  /* --- Identity --- */
  direction_t ai_player; /**< Which player the AI controls. */
  game_phase_t phase;    /**< Current phase (bidding or play). */

  /* --- Visible hands --- */
  hand_t own_hand;    /**< The AI's own hand (always visible). */
  hand_t dummy_hand;  /**< The dummy's hand (visible once play starts). */
  bool dummy_visible; /**< True once phase == PHASE_PLAY. */

  /* --- Contract --- */
  color_t trump;        /**< Trump suit for this deal. */
  int contract_level;   /**< Contract level (1-7). */
  direction_t declarer; /**< Declarer (dummy = get_partner(declarer)). */
  vulnerability_t vulnerability; /**< Affects score calculation. */

  /* --- Cumulative Chicago scores --- */
  int ns_score; /**< Cumulative score for the NS pair. */
  int ew_score; /**< Cumulative score for the EW pair. */

  /* --- Current state --- */
  direction_t current_player; /**< Whose turn it is. */
  trick_t current_trick; /**< Cards on the table (id==-1: not yet played). */
  int tricks_won[4];     /**< Tricks won per player, indexed by direction_t. */
  int cards_left[4]; /**< Cards remaining per player, indexed by direction_t.
                           Cached to avoid recomputing in Monte Carlo loops. */

  /* --- Public history (root only) --- */
  played_trick_t played_tricks[13]; /**< All completed tricks. Used to derive
                                         known_void and unseen_cards. */
  int played_trick_count;           /**< Number of completed tricks so far. */

  /* --- Precomputed inference --- */
  suit_bitboard_t known_void[4][4]; /**< known_void[player][suit]: player is
                                         known void in that suit. */
  hand_t unseen_cards;              /**< Cards not in own_hand, dummy_hand, or
                                         played tricks: the pool to distribute
                                         when sampling worlds. */
} ai_view_t;

/**
 * @struct ai_node_t
 * @brief Lightweight game state for search tree nodes (F30-F36).
 *
 * Identical to ai_view_t but without played_tricks, since that history is
 * already encoded in known_void and unseen_cards at root construction time.
 * Minimises memory copies during tree traversal.
 */
typedef struct ai_node
{
  /* --- Identity --- */
  direction_t ai_player;
  game_phase_t phase;

  /* --- Visible hands --- */
  hand_t own_hand;
  hand_t dummy_hand;
  bool dummy_visible;

  /* --- Contract --- */
  color_t trump;
  int contract_level;
  direction_t declarer;
  vulnerability_t vulnerability;

  /* --- Current state --- */
  direction_t current_player;
  trick_t current_trick;
  int tricks_won[4];
  int cards_left[4]; /**< Updated as cards are played during simulation. */

  /* --- Inference (copied from root, updated during simulation) --- */
  suit_bitboard_t known_void[4][4];
  hand_t unseen_cards;
} ai_node_t;

/**
 * @struct search_context_t
 * @brief Immutable contract information shared across all nodes of a search.
 *
 * These values never change during a simulation. Storing them once and
 * passing a const pointer to recursive functions avoids copying them into
 * every node.
 */
typedef struct search_context
{
  color_t trump;        /**< Trump suit for this deal. */
  int contract_level;   /**< Contract level (1-7). */
  direction_t declarer; /**< Who is declarer. */
  vulnerability_t
      vulnerability; /**< Affects undertrick / overtrick scoring. */
} search_context_t;

/**
 * @struct sim_node_t
 * @brief Minimal node for the perfect-information minimax inside a PIMC
 * sample.
 *
 * Once PIMC has sampled a world (distributed unseen_cards to hidden players),
 * all four hands are known. This struct holds only what changes at each node
 * during the minimax traversal. The search_context_t is passed separately.
 */
typedef struct sim_node
{
  hand_t hands[4];            /**< All four hands, fully known in this world.
                                   Indexed by direction_t. */
  trick_t current_trick;      /**< Cards on the table (id==-1: not played). */
  direction_t current_player; /**< Whose turn it is. */
  int tricks_ns;              /**< Tricks won by North-South. */
  int tricks_ew;              /**< Tricks won by East-West. */
} sim_node_t;

#endif /* AI_VIEW_H */
