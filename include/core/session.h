/**
 * @file session.h
 * @brief Session management for Bridge matches.
 */

#ifndef SESSION_H
#define SESSION_H

#include "core/game.h"
#include "utils/config.h"

/**
 * @struct session_t
 * @brief Represents a match or tournament session consisting of multiple
 * games.
 */
typedef struct session
{
  config_info_t *config;  /**< Reference to the global configuration. */
  game_t *current_game;   /**< The game currently being played. */
  game_t **games_history; /**< Dynamic array of pointers to completed games. */
  int games_count;        /**< Number of games completed in this session. */
  int max_history;        /**< Current capacity of the games_history array. */

  int total_ns_score; /**< Cumulative session score for NS. */
  int total_ew_score; /**< Cumulative session score for EW. */
} session_t;

/**
 * @brief Initialize a new session.
 */
session_t *session_new (config_info_t *config);

/**
 * @brief Free a session and all its associated games.
 */
void session_free (session_t *session);

/**
 * @brief Add a finished game to the session history.
 */
void session_add_game (session_t *session, game_t *game);

#endif /* SESSION_H */
