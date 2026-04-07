/**
 * @file defensive.h
 * @brief Defensive heuristic — minimise risk of going down (F31).
 *
 * Evaluates a sim_node_t by counting only guaranteed (sure) tricks
 * and heavily penalising any shortfall vs the contract target.
 * Ignores overtricks and slam bonuses entirely.
 *
 * Best used when:
 * - Declarer is vulnerable (going down is very costly)
 * - The contract is tight and the hand is on a limit
 * - Deal 4 (all vulnerable) where mistakes are catastrophic
 *
 * @see opportunist.h
 * @see strategist.h
 * @see heuristic.h
 * @see ai_view.h   sim_node_t, search_context_t
 */

#ifndef BRIDGE_AI_DEFENSIVE_H
#define BRIDGE_AI_DEFENSIVE_H

#include "ai/ai_view.h"

/**
 * @brief Defensive evaluation function.
 *
 * @param node  Fully-determined sim node (all hands known).
 * @param ctx   Immutable search context (trump, contract, vulnerability).
 * @return      Score from the declarer's perspective. Higher = better.
 */
int heuristic_defensive (const sim_node_t *node, const search_context_t *ctx);

#endif /* BRIDGE_AI_DEFENSIVE_H */
