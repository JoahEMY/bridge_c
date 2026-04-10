/**
 * @file base_evaluator.h
 * @brief Base evaluation function used by the three AI evaluators.
 */

#ifndef BASE_EVALUATOR_H
#define BASE_EVALUATOR_H

#include "core/game.h"

int base_evaluation (const game_t *state, direction_t player);
#endif /* BASE_EVALUATOR_H */
