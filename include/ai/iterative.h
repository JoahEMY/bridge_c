/**
 * @file iterative.h
 * @brief Iterative deepening ExpectiMinimax (F33).
 *
 * Wraps expectiminimax() in a depth loop from 1 to cfg->max_depth.
 * After each completed depth the best card is saved as a fallback.
 * Returns the best card from the deepest fully completed search
 * when the time budget (F29) expires (anytime behaviour).
 *
 * Activated by --ai-mode iterative (AI_EXPECTIMINIMAX in settings_t).
 *
 * @see expectiminimax.h
 * @see search_config.h
 * @see ai_view.h   ai_view_t
 */

#ifndef BRIDGE_AI_ITERATIVE_H
#define BRIDGE_AI_ITERATIVE_H

#include "ai_view.h"
#include "core/card.h"
#include "search_config.h"

/**
 * @brief Select the best card using iterative deepening ExpectiMinimax.
 *
 * Searches at depth 1, 2, … up to cfg->max_depth over N_WORLDS
 * determinised worlds per depth. Returns the best card from the
 * last fully completed depth before the time budget expires.
 *
 * Falls back to the first legal card if even depth 1 cannot complete.
 *
 * @param view  Root AI view (imperfect information).
 * @param cfg   Search configuration (max_depth, time_limit, heuristic).
 * @return      Best card found within the time budget. id==-1 on error.
 *
 * @note cfg->start_time must be set by the caller before this call.
 */
card_t best_play_iterative (const ai_view_t *view, search_config_t *cfg);

#endif /* BRIDGE_AI_ITERATIVE_H */
