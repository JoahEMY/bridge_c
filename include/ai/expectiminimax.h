/**
 * @file expectiminimax.h
 * @brief ExpectiMinimax search algorithm (F30, F32).
 *
 * Implements the ExpectiMinimax algorithm for Bridge:
 * - MAX nodes  : declarer and dummy maximise the score
 * - MIN nodes  : defenders (East and West) minimise the score
 * - CHANCE nodes: transitions between tricks (uniform distribution
 *                 over the determinized world)
 *
 * Alpha-beta pruning is applied on MAX/MIN nodes to reduce the
 * search space. CHANCE nodes do not prune.
 *
 * The search depth is controlled via --ai-expecti-depth (F32).
 * The thinking time is bounded via --ai-time (F29): the best
 * move found so far is returned if the budget expires mid-search.
 *
 * @see iterative.h  (F33 — iterative deepening wrapper)
 * @see search_config.h
 */

#ifndef BRIDGE_AI_EXPECTIMINIMAX_H
#define BRIDGE_AI_EXPECTIMINIMAX_H

#include "../core/game.h"
#include "search_config.h"

/* ------------------------------------------------------------------ */
/*  Node types                                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief Type of an ExpectiMinimax node.
 *
 * Determines the update rule applied at each node during the search.
 */
typedef enum node_type
{
  NODE_MAX,   /**< Declarer or dummy: maximise. */
  NODE_MIN,   /**< Defender (East or West): minimise. */
  NODE_CHANCE /**< Trick transition: average over outcomes. */
} node_type_t;

/* ------------------------------------------------------------------ */
/*  Public interface                                                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Select the best card using ExpectiMinimax over N worlds (F30).
 *
 * Generates N_WORLDS determinized worlds via sample_world(), runs
 * expectiminimax() on each, and returns the card with the highest
 * average score across all worlds.
 *
 * N_WORLDS defaults to 50 but may be overridden at compile time.
 *
 * @param state  Real (partial-information) game state.
 * @param cfg    Search configuration (depth, time limit, heuristic).
 * @return       Best card to play according to the heuristic.
 */
card_t best_play_expecti (const game_t *state, search_config_t *cfg);

/**
 * @brief Core ExpectiMinimax recursive function.
 *
 * Explores the game tree from @p state up to @p depth plies.
 * Uses alpha-beta pruning on MAX/MIN nodes (F30).
 * Checks cfg->time_limit at every node and returns early if
 * the budget is exceeded (F29), setting cfg->time_exceeded.
 *
 * @param state  Current game state (a determinized world).
 * @param depth  Remaining search depth.
 * @param alpha  Alpha bound for pruning (pass -FLT_MAX at root).
 * @param beta   Beta bound for pruning (pass +FLT_MAX at root).
 * @param cfg    Search configuration (heuristic, time budget).
 * @return       Minimax value of the position.
 */
float expectiminimax (const game_t *state, int depth, float alpha, float beta,
                      search_config_t *cfg);

/**
 * @brief Determine the node type for the current game state.
 *
 * - If the current player is declarer or dummy → NODE_MAX
 * - If the current player is East or West      → NODE_MIN
 * - At trick boundaries (all 4 cards played)   → NODE_CHANCE
 *
 * @param state  Current game state.
 * @return       Node type.
 */
node_type_t expectiminimax_node_type (const game_t *state);

#endif /* BRIDGE_AI_EXPECTIMINIMAX_H */
