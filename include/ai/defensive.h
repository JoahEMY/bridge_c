/**
 * @file defensive.h
 * @brief Defensive heuristic — minimise risk of going down (F31).
 *
 * This heuristic evaluates a game state by counting only guaranteed
 * tricks (sure tricks) and heavily penalising any shortfall against
 * the contract. It completely ignores overtricks and slam potential.
 *
 * Best used when:
 * - Declarer is vulnerable (going down is very costly)
 * - The contract is tight and the hand is on a limit
 * - Deal 4 (all vulnerable) where mistakes are catastrophic
 *
 * @see opportunist.h
 * @see strategist.h
 * @see heuristic.h
 */

#ifndef BRIDGE_AI_DEFENSIVE_H
#define BRIDGE_AI_DEFENSIVE_H

#include "core/game.h"

/**
 * @brief Defensive evaluation function.
 *
 * Evaluates a game state by:
 * - Counting only certain (sure) tricks for declarer and dummy
 * - Heavily penalising any gap between guaranteed tricks and contract
 * - Doubling the penalty when declarer is vulnerable
 * - Adding an extra penalty when the contract is doubled/redoubled
 * - Ignoring overtricks entirely (surplus tricks score 0)
 * - Ignoring slam bonuses (too risky to chase)
 *
 * @param state  Current game state (may be a determinized world).
 * @return       Evaluation score from declarer's perspective.
 *               Higher = better for declarer (less negative = safer).
 *
 * @note Used directly by ExpectiMinimax when ai_expecti_scoring="defensive"
 *       or selected automatically by ai_select_heuristic() when vulnerable.
 */
int heuristic_defensive (const game_t *state);

#endif /* BRIDGE_AI_DEFENSIVE_H */
