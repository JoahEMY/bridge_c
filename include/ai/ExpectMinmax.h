/**
 * @file expectiminimax.h
 * @brief Expectiminimax algorithm for Bridge AI decision making.
 * @details Implements expectiminimax with chance nodes for unknown cards.
 */

#ifndef EXPECTIMINIMAX_H
#define EXPECTIMINIMAX_H

#include "../core/game.h"
#include "../core/type.h"
#include <stdbool.h>

// ============================================================================
// Types and Structures
// ============================================================================

/**
 * @struct ai_result_t
 * @brief Result of the expectiminimax algorithm.
 */
typedef struct ai_result
{
  card_t best_card;  /** Best card to play according to the algorithm. */
  float expected_value; /** Expected value (score) of this move. */
  int nodes_explored;   /** Number of nodes explored (for statistics). */
} ai_result_t;

/**
 * @enum node_type_t
 * @brief Type of node in the expectiminimax tree.
 */
typedef enum node_type
{
  NODE_MAX,    /** Maximizing node (AI or partner). */
  NODE_MIN,    /** Minimizing node (opponents). */
  NODE_CHANCE  /** Chance node (unknown card distribution). */
} node_type_t;


#endif /* EXPECTIMINIMAX_H */