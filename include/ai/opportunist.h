/**
 * @file opportunist.h
 * @brief Opportunist heuristic — maximise Chicago score (F31).
 *
 * This heuristic evaluates a game state by projecting the best
 * possible score under Chicago scoring rules. It aggressively
 * targets game bonuses (300/500), slam bonuses (500/750/1000/1500)
 * and overtricks, without concern for risk.
 *
 * Best used when:
 * - Declarer is not vulnerable (low penalty for going down)
 * - The hand has slam potential
 * - The score needs to be recovered on the last deal
 *
 * @see defensive.h
 * @see strategist.h
 * @see heuristic.h
 */

#ifndef BRIDGE_AI_OPPORTUNIST_H
#define BRIDGE_AI_OPPORTUNIST_H

#include "core/game.h"

/**
 * @brief Opportunist evaluation function.
 *
 * Projects the final score using:
 * - Tricks already won (weighted heavily)
 * - Sure tricks remaining in both declarer and dummy hands
 * - Chicago game/slam bonuses if projected tricks reach threshold
 * - Overtrick bonuses (especially valuable when doubled)
 * - Vulnerability-adjusted slam targeting
 *
 * Does NOT penalise going down — purely maximises upside.
 *
 * @param state  Current game state (may be a determinized world).
 * @return       Evaluation score from declarer's perspective.
 *               Higher = better for declarer.
 *
 * @note Used directly by ExpectiMinimax when ai_expecti_scoring="opportunist"
 *       or selected automatically by ai_select_heuristic() on deal 4
 *       when trailing.
 */
int heuristic_opportunist (const game_t *state);

#endif /* BRIDGE_AI_OPPORTUNIST_H */
