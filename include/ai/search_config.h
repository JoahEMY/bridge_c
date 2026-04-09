/**
 * @file search_config.h
 * @brief Search configuration shared by all algorithms (F29-F36).
 */

#ifndef BRIDGE_AI_SEARCH_CONFIG_H
#define BRIDGE_AI_SEARCH_CONFIG_H

#include "ai/ai_view.h"
#include "ai/heuristic.h"
#include <stdbool.h>
#include <time.h>

typedef struct search_config
{
  const ai_config_t *ai;      /**< Resolved heuristic (never AI_AUTO). */
  int max_depth;              /**< Max search depth (F32). */
  double time_limit;          /**< Thinking time in seconds (F29). */
  struct timespec start_time; /**< Wall-clock value at search start. */
  bool time_exceeded;         /**< Set true when budget spent. */
  bool debug;                 /**< Enable debug output. */
} search_config_t;

bool search_time_exceeded (search_config_t *cfg);
double search_elapsed (const search_config_t *cfg);

/* ------------------------------------------------------------------ */
/*  ai_view.h builders — declared here because ai_view.h is read-only  */
/* ------------------------------------------------------------------ */

/**
 * @brief Build an ai_view_t from the current game_t.
 *
 * Only place in the AI module that reads game_t directly.
 * Must be called once before any search algorithm.
 *
 * @param state  Current game state (PHASE_PLAY).
 * @return       Fully initialised ai_view_t.
 */
ai_view_t ai_view_build (const game_t *state);

/**
 * @brief Convert an ai_view_t to a lightweight ai_node_t.
 *
 * @param view  Root AI view.
 * @return      ai_node_t without the played_tricks history.
 */
ai_node_t ai_node_from_view (const ai_view_t *view);

/**
 * @brief Extract the immutable search context from an ai_view_t.
 *
 * @param view  Root AI view.
 * @return      search_context_t (trump, contract_level, declarer, vul).
 */
search_context_t search_context_build (const ai_view_t *view);

#endif /* BRIDGE_AI_SEARCH_CONFIG_H */
