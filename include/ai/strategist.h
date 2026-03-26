/**
 * @file strategist.h
 * @brief Strategist heuristic — control game flow and position (F31).
 *
 * This heuristic evaluates a game state based on positional factors:
 * who controls each suit, which defender is dangerous, how many entries
 * exist to dummy, and whether defenders are under squeeze pressure.
 * It does not directly compute the Chicago score.
 *
 * Best used when:
 * - Declarer is not vulnerable and has deals remaining
 * - The hand requires careful management of entries and communications
 * - A squeeze or end-play situation is developing
 * - The contract depends on avoiding the dangerous hand
 *
 * @see opportunist.h
 * @see defensive.h
 * @see heuristic.h
 */

#ifndef BRIDGE_AI_STRATEGIST_H
#define BRIDGE_AI_STRATEGIST_H

#include "core/game.h"

/**
 * @brief Strategist evaluation function.
 *
 * Evaluates a game state by measuring positional control:
 * - Suit control: bonus for each suit where declarer or dummy
 *   holds the highest remaining card
 * - Entries to dummy: bonus for each entry (high card or ruff)
 *   that allows accessing dummy's long suits
 * - Dangerous hand avoidance: penalty if the dangerous defender
 *   (the one with established winners) is likely to gain the lead
 * - Squeeze pressure: bonus for each suit where a defender is
 *   the sole stopper (potential squeeze victim)
 * - Trump management: bonus/penalty based on trump economy
 *   when the contract is in a suit (not NT)
 *
 * @param state  Current game state (may be a determinized world).
 * @return       Evaluation score from declarer's perspective.
 *               Higher = better for declarer.
 *
 * @note Used directly by ExpectiMinimax when ai_expecti_scoring="strategist"
 *       or selected automatically by ai_select_heuristic() when non-vulnerable
 *       with remaining deals.
 */
int heuristic_strategist (const game_t *state);

/**
 * @brief Identify the dangerous defender.
 *
 * The dangerous hand is the defender who, if given the lead,
 * can cash established winners. Used by both heuristic_strategist()
 * and heuristic_defensive().
 *
 * @param state  Current game state.
 * @return       Direction of the more dangerous defender.
 */
direction_t ai_get_danger_hand (const game_t *state);

/**
 * @brief Count entries from declarer's hand to dummy.
 *
 * An entry is a card in dummy that is currently the highest
 * remaining card of its suit, or a trump card if dummy has
 * fewer trumps than declarer (ruff entry).
 *
 * @param state  Current game state.
 * @return       Number of estimated entries to dummy.
 */
int ai_count_entries_to_dummy (const game_t *state);

#endif /* BRIDGE_AI_STRATEGIST_H */
