/**
 * @file opportunist.h
 * @brief Opportunist heuristic — maximise Chicago score (F31).
 *
 * Evaluates a sim_node_t by projecting the final score aggressively:
 * targets game bonuses (300/500), slam bonuses (500/750/1000/1500)
 * and overtricks without concern for the risk of going down.
 *
 * Best used when:
 * - Declarer is not vulnerable (low penalty for going down)
 * - The hand has slam potential
 * - The side is trailing on the last Chicago deal
 *
 * @see defensive.h
 * @see strategist.h
 * @see heuristic.h
 * @see ai_view.h   sim_node_t, search_context_t
 */

#ifndef BRIDGE_AI_OPPORTUNIST_H
#define BRIDGE_AI_OPPORTUNIST_H

#include "ai/ai_view.h"

/**
 * @brief Opportunist evaluation function.
 *
 * @param node  Fully-determined sim node (all hands known).
 * @param ctx   Immutable search context (trump, contract, vulnerability).
 * @return      Score from the declarer's perspective. Higher = better.
 */
int heuristic_opportunist (const sim_node_t *node,
                           const search_context_t *ctx);

#endif /* BRIDGE_AI_OPPORTUNIST_H */
