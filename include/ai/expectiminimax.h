/**
 * @file expectiminimax.h
 * @brief ExpectiMinimax with alpha-beta pruning (F30, F32).
 *
 * Operates on sim_node_t (all hands known) + search_context_t (immutable).
 * Three node types: MAX (declarer/dummy), MIN (defenders), CHANCE (trick end).
 *
 * @see ai_view.h        sim_node_t, search_context_t
 * @see search_config.h  search_config_t
 * @see sampling/determinization.h  sample_world()
 */

#ifndef BRIDGE_AI_EXPECTIMINIMAX_H
#define BRIDGE_AI_EXPECTIMINIMAX_H

#include "ai/ai_view.h"
#include "ai/search_config.h"
#include "core/card.h"

/* ------------------------------------------------------------------ */
/*  Node type                                                           */
/* ------------------------------------------------------------------ */

/**
 * @brief Type of an ExpectiMinimax tree node.
 */
typedef enum node_type
{
  NODE_MAX,   /**< Declarer or dummy: maximise. */
  NODE_MIN,   /**< Defender (East or West): minimise. */
  NODE_CHANCE /**< Trick boundary: uniform average over outcomes. */
} node_type_t;

/* ------------------------------------------------------------------ */
/*  Core algorithm                                                      */
/* ------------------------------------------------------------------ */

/**
 * @brief Determine the node type for the current sim_node_t.
 *
 * @param node  Current sim node.
 * @param ctx   Search context (declarer).
 * @return      NODE_MAX, NODE_MIN or NODE_CHANCE.
 */
node_type_t expectiminimax_node_type (const sim_node_t *node,
                                      const search_context_t *ctx);

/**
 * @brief Core recursive ExpectiMinimax with alpha-beta pruning.
 *
 * Stops when depth == 0, the deal is finished, or the time budget
 * (F29) is exceeded. Alpha-beta is applied on MAX/MIN nodes only.
 *
 * @param node   Fully-determined sim node.
 * @param ctx    Immutable contract context.
 * @param depth  Remaining search depth (F32).
 * @param alpha  Alpha bound (-FLT_MAX at root).
 * @param beta   Beta bound (+FLT_MAX at root).
 * @param cfg    Search configuration (heuristic, time budget).
 * @return       Minimax value of the position.
 */
float expectiminimax (const sim_node_t *node, const search_context_t *ctx,
                      int depth, float alpha, float beta,
                      search_config_t *cfg);

/**
 * @brief Select the best card via ExpectiMinimax over N_WORLDS samples.
 *
 * Generates N_WORLDS determinised worlds (sample_world) and runs
 * expectiminimax on each. Returns the card with the highest average score.
 *
 * @param view  Root AI view (imperfect information).
 * @param cfg   Search configuration (depth, time, heuristic).
 * @return      Best card to play. id == -1 on error.
 */
card_t best_play_expecti (const ai_view_t *view, search_config_t *cfg);

/* ------------------------------------------------------------------ */
/*  Public wrappers used by iterative.c, pimc.c and ismcts.c           */
/* ------------------------------------------------------------------ */

/**
 * @brief Collect legal cards for the current player in a sim_node_t.
 *
 * @param node  Current sim node.
 * @param ctx   Search context.
 * @param out   Output array (13 slots minimum).
 * @return      Number of legal cards written to out.
 */
int sim_legal_moves_pub (const sim_node_t *node, const search_context_t *ctx,
                         card_t out[13]);

/**
 * @brief Run expectiminimax after applying one card from the root.
 *
 * Convenience wrapper: applies @p card to @p node then calls
 * expectiminimax with full alpha-beta bounds.
 *
 * @param node   Root sim node (before the card is played).
 * @param ctx    Search context.
 * @param card   Card to play.
 * @param depth  Search depth.
 * @param cfg    Search configuration.
 * @return       Minimax value after playing the card.
 */
float expectiminimax_from_card (const sim_node_t *node,
                                const search_context_t *ctx, card_t card,
                                int depth, search_config_t *cfg);

/**
 * @brief Apply one card to a sim_node_t and return the resulting state.
 *
 * Public wrapper around the internal sim_apply_card() function.
 * Used by ismcts.c during the selection and expansion phases.
 *
 * @param node  Current sim node.
 * @param ctx   Search context (trump for trick resolution).
 * @param card  Card to play.
 * @return      Updated sim_node_t after the card is played.
 */
sim_node_t sim_apply_card_pub (const sim_node_t *node,
                               const search_context_t *ctx, card_t card);

#endif /* BRIDGE_AI_EXPECTIMINIMAX_H */
