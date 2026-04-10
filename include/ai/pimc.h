/**
 * @file pimc.h
 * @brief Perfect Information Monte Carlo search (F35).
 *
 * Generates n_samples random worlds via sample_world() and runs
 * ExpectiMinimax on each. Returns the card with the highest average score.
 *
 * Activated by --ai-mode pimc (AI_PIMC in settings_t).
 * Sample count set by --ai-pimc-samples (default: PIMC_DEFAULT_SAMPLES).
 *
 * @see expectiminimax.h
 * @see sampling/determinization.h
 * @see ai_view.h   ai_view_t
 */

#ifndef BRIDGE_AI_PIMC_H
#define BRIDGE_AI_PIMC_H

#include "ai/ai_view.h"
#include "ai/search_config.h"
#include "core/card.h"

/** @brief Default sample count when --ai-pimc-samples is not set. */
#define PIMC_DEFAULT_SAMPLES 100

/**
 * @brief Select the best card using Perfect Information Monte Carlo.
 *
 * @param view      Root AI view (imperfect information).
 * @param cfg       Search configuration (depth, time limit, heuristic).
 * @param n_samples Number of random worlds to sample and evaluate.
 * @return          Card with the highest average score. id==-1 on error.
 *
 * @note cfg->start_time must be set by the caller before this call.
 */
card_t best_play_pimc (const ai_view_t *view, search_config_t *cfg,
                       int n_samples);

#endif /* BRIDGE_AI_PIMC_H */
