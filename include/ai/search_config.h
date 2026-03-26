/**
 * @file search_config.h
 * @brief Search configuration shared by all search algorithms (F29-F36).
 *
 * Defines the search_config_t structure used by ExpectiMinimax,
 * Iterative Deepening, PIMC and ISMCTS. Also provides the
 * time budget helpers used for F29 (bounded thinking time).
 */

#ifndef BRIDGE_AI_SEARCH_CONFIG_H
#define BRIDGE_AI_SEARCH_CONFIG_H

#include "../core/game.h"
#include "heuristic.h"
#include <stdbool.h>
#include <time.h>

/* ------------------------------------------------------------------ */
/*  Search configuration                                                */
/* ------------------------------------------------------------------ */

/**
 * @brief Configuration passed to all search algorithm functions.
 *
 * Centralises the parameters that control the search: which heuristic
 * to use, the depth limit, the time budget and the start time for
 * elapsed-time checks (F29).
 */
typedef struct search_config
{
  const ai_config_t *ai; /**< Resolved heuristic configuration. */
  int max_depth;         /**< Maximum search depth (F32). */
  double time_limit;     /**< Thinking time budget in seconds (F29). */
  clock_t start_time;    /**< Clock value at search start (F29). */
  bool time_exceeded;    /**< Set to true when budget is spent. */
} search_config_t;

/* ------------------------------------------------------------------ */
/*  Time budget helpers (F29)                                          */
/* ------------------------------------------------------------------ */

/**
 * @brief Check whether the thinking time budget has been exceeded.
 *
 * Compares elapsed wall-clock time against cfg->time_limit.
 * Sets cfg->time_exceeded to true on first expiry so callers
 * can propagate the flag without re-checking the clock.
 *
 * @param cfg  Search configuration to check and update.
 * @return     true if the budget is spent.
 */
bool search_time_exceeded (search_config_t *cfg);

/**
 * @brief Return elapsed time in seconds since cfg->start_time.
 *
 * @param cfg  Search configuration.
 * @return     Elapsed time in seconds.
 */
double search_elapsed (const search_config_t *cfg);

/* ------------------------------------------------------------------ */
/*  Legal moves helpers shared by search algorithms                    */
/* ------------------------------------------------------------------ */

/**
 * @brief Collect all legal cards for the current player.
 *
 * Wraps game_is_legal_move() for every card remaining in the
 * current player's hand and fills the output array.
 *
 * @param state   Current game state.
 * @param out     Output array (caller must provide at least 13 slots).
 * @return        Number of legal cards written to out.
 */
int search_get_legal_moves (const game_t *state, card_t out[13]);

#endif /* BRIDGE_AI_SEARCH_CONFIG_H */
