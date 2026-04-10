/**
 * @file strategist.h
 * @brief Strategist heuristic — control game flow and position (F31).
 *
 * Evaluates a sim_node_t based on positional factors: suit control,
 * entries to dummy, danger-hand avoidance and squeeze pressure.
 * Does not directly compute the Chicago score.
 *
 * Best used when:
 * - Declarer is not vulnerable and deals remain
 * - Careful management of entries and communications is required
 * - A squeeze or end-play is developing
 * - The contract depends on avoiding the dangerous defender
 *
 * @see opportunist.h
 * @see defensive.h
 * @see heuristic.h
 * @see ai_view.h   sim_node_t, search_context_t
 */

#ifndef BRIDGE_AI_STRATEGIST_H
#define BRIDGE_AI_STRATEGIST_H

#include "ai/ai_view.h"
#include "core/type.h"

/**
 * @brief Strategist evaluation function.
 *
 * @param node  Fully-determined sim node (all hands known).
 * @param ctx   Immutable search context (trump, contract, vulnerability).
 * @return      Score from the declarer's perspective. Higher = better.
 */
int heuristic_strategist (const sim_node_t *node, const search_context_t *ctx);

/**
 * @brief Identify the more dangerous defender.
 *
 * The danger hand is the defender with the longest established suit
 * combined with master cards. Exposed for use by other modules.
 *
 * @param node  Fully-determined sim node.
 * @param ctx   Search context (declarer).
 * @return      Direction of the danger-hand defender.
 */
direction_t ai_get_danger_hand (const sim_node_t *node,
                                const search_context_t *ctx);

/**
 * @brief Count entries from the declarer's hand to dummy.
 *
 * An entry exists when dummy holds the master card in a suit or
 * has trumps available for ruffing (fewer trumps than declarer).
 *
 * @param node  Fully-determined sim node.
 * @param ctx   Search context (trump, declarer).
 * @return      Number of estimated entries to dummy.
 */
int ai_count_entries_to_dummy (const sim_node_t *node,
                               const search_context_t *ctx);

#endif /* BRIDGE_AI_STRATEGIST_H */
