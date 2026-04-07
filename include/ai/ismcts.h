/**
 * @file ismcts.h
 * @brief Information Set Monte Carlo Tree Search (F36).
 *
 * Single shared tree over all worlds. Each iteration samples a fresh
 * world, then runs: Selection (UCB) → Expansion → Simulation → Backprop.
 * The most visited root child is returned (robust best).
 *
 * UCB formula (availability-adjusted):
 *   UCB(n) = score/visits + C * sqrt(log(avail) / visits)
 *
 * Activated by --ai-mode ismcts.
 *
 * @see ai_view.h   ai_view_t, sim_node_t, search_context_t
 * @see expectiminimax.h  sim_apply_card_pub(), sim_legal_moves_pub()
 * @see pdp/references/CowlingPowleyWhitehouse2012.pdf
 */

#ifndef BRIDGE_AI_ISMCTS_H
#define BRIDGE_AI_ISMCTS_H

#include "ai/ai_view.h"
#include "ai/search_config.h"
#include "core/card.h"
#include "core/type.h"

/** @brief UCB exploration constant. */
#define ISMCTS_UCB_C 1.41f

/** @brief Maximum branching factor (13 cards in a hand). */
#define ISMCTS_MAX_CHILDREN 13

/* ------------------------------------------------------------------ */
/*  Tree node                                                           */
/* ------------------------------------------------------------------ */

/**
 * @brief A node in the ISMCTS shared tree.
 *
 * Represents the action (card played) that led to this state.
 * Counts and scores accumulate across all worlds that pass through.
 */
typedef struct ismcts_node
{
  card_t card;        /**< Card played to reach this node. */
  direction_t player; /**< Player who played it. */

  int visits;        /**< Times this node was visited. */
  float total_score; /**< Cumulative score across all visits. */
  int availability;  /**< Worlds in which this node was a legal option. */

  struct ismcts_node *children[ISMCTS_MAX_CHILDREN];
  int n_children;
  struct ismcts_node *parent;
} ismcts_node_t;

/* ------------------------------------------------------------------ */
/*  Public interface                                                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Select the best card using ISMCTS.
 *
 * Runs iterations until cfg->time_limit is exhausted (F29).
 * Returns the most visited legal child of the root.
 *
 * @param view  Root AI view (imperfect information).
 * @param cfg   Search configuration (time_limit, heuristic).
 * @return      Most visited legal card. id==-1 on error.
 */
card_t best_play_ismcts (const ai_view_t *view, search_config_t *cfg);

/**
 * @brief Allocate and initialise a new ISMCTS node.
 *
 * @param card    Card played to reach this node.
 * @param player  Player who played it.
 * @param parent  Parent node (NULL for the root).
 * @return        Newly allocated node, or NULL on failure.
 */
ismcts_node_t *ismcts_node_new (card_t card, direction_t player,
                                ismcts_node_t *parent);

/**
 * @brief Recursively free an ISMCTS tree.
 *
 * @param node  Root of the subtree to free (may be NULL).
 */
void ismcts_free_tree (ismcts_node_t *node);

/**
 * @brief Compute the UCB score for a node.
 *
 * Returns FLT_MAX for unvisited nodes (guaranteed exploration).
 *
 * @param node  Node to score.
 * @return      UCB value.
 */
float ismcts_ucb_score (const ismcts_node_t *node);

#endif /* BRIDGE_AI_ISMCTS_H */
