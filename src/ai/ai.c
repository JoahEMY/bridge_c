/**
 * @file ai.c
 * @brief Public entry point for the Bridge AI module (F29-F37).
 *
 * Builds ai_view_t once from game_t, then dispatches to the
 * appropriate search algorithm. This is the only place that
 * reads game_t directly.
 */

#define _POSIX_C_SOURCE 200809L
#include "ai/ai.h"
#include "ai/ai_view.h"
#include "ai/auction.h"
#include "ai/expectiminimax.h"
#include "ai/heuristic.h"
#include "ai/ismcts.h"
#include "ai/iterative.h"
#include "ai/pimc.h"
#include "ai/search_config.h"
#include "core/game.h"
#include "core/type.h"
#include "utils/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define AI_DEFAULT_DEPTH 10
#define AI_DEFAULT_TIME 5.0
#define AI_DEFAULT_SAMPLES 100

/* ------------------------------------------------------------------ */
/*  Build search config from settings                                   */
/* ------------------------------------------------------------------ */

static search_config_t
build_config (const ai_view_t *view, const game_t *state)
{
  search_config_t cfg;

  ai_heuristic_type_t type
      = heuristic_from_string (state->settings.ai_expecti_scoring);

  if (type == AI_AUTO)
    type = select_heuristic (view);

  cfg.ai = &ai_table[type];
  cfg.max_depth = (state->settings.ai_expecti_depth > 0)
                      ? state->settings.ai_expecti_depth
                      : AI_DEFAULT_DEPTH;
  cfg.time_limit = (state->settings.ai_time > 0)
                       ? (double)state->settings.ai_time
                       : AI_DEFAULT_TIME;
  clock_gettime (CLOCK_MONOTONIC, &cfg.start_time);
  cfg.time_exceeded = false;
  cfg.debug = state->settings.debug;

  if (cfg.debug)
    fprintf (stdout,
             "[DEBUG] build_config complete: max_depth=%d, time_limit=%.1f\n",
             cfg.max_depth, cfg.time_limit);

  return cfg;
}

/* ------------------------------------------------------------------ */
/*  Card selection                                                      */
/* ------------------------------------------------------------------ */

card_t
ai_select_card (const game_t *state)
{
  /* AI_RANDOM: no view needed */
  if (state->settings.ai_mode == AI_RANDOM)
    {
      /* Collect legal moves directly from game_t */
      card_t legal[13];
      int n = 0;
      const hand_t *hand = &state->player_list[state->current_player].hand;
      for (int suit = CLUB; suit <= SPADE; suit++)
        for (int bit = 0; bit <= 12; bit++)
          if (hand->suits[suit] & (1u << bit))
            {
              card_t c = card_create ((color_t)suit, (value_t)(bit + 2));
              if (game_is_legal_move (state, state->current_player, c))
                legal[n++] = c;
            }
      if (n == 0)
        {
          card_t inv = { .id = -1 };
          return inv;
        }
      return legal[rand () % n];
    }

  /* Build the AI view once — only access to game_t in this module */
  if (state->settings.debug)
    fprintf (
        stdout,
        "[DEBUG] ai_select_card: current_player=%s, dummy=%s, declarer=%s\n",
        direction_to_string (state->current_player),
        direction_to_string (state->dummy),
        direction_to_string (state->declarer));

  ai_view_t view = ai_view_build (state);

  if (state->settings.debug)
    {
      fprintf (
          stdout,
          "[DEBUG] ai_view_build complete: ai_player=%s, current_player=%s\n",
          direction_to_string (view.ai_player),
          direction_to_string (view.current_player));
      fprintf (stdout,
               "[DEBUG]   own_hand cards=%d, dummy_hand cards=%d, "
               "dummy_visible=%d\n",
               hand_count (&view.own_hand), hand_count (&view.dummy_hand),
               view.dummy_visible);
    }

  search_config_t cfg = build_config (&view, state);

  switch (state->settings.ai_mode)
    {
    case AI_EXPECTIMINIMAX:
      return best_play_iterative (&view, &cfg);

    case AI_PIMC:
      {
        int n = (state->settings.ai_pimc_samples > 0)
                    ? state->settings.ai_pimc_samples
                    : AI_DEFAULT_SAMPLES;
        return best_play_pimc (&view, &cfg, n);
      }

    case AI_ISMCTS:
      return best_play_ismcts (&view, &cfg);

    default:
      return best_play_iterative (&view, &cfg);
    }
}

/* ------------------------------------------------------------------ */
/*  Bid selection                                                        */
/* ------------------------------------------------------------------ */

bid_t
ai_select_bid (const game_t *state)
{
  return auction_select_bid (state);
}
