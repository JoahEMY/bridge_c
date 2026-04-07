/**
 * @file save.h
 * @brief API for Bridge game persistence (Serialization and Parsing).
 */

#ifndef SAVE_H
#define SAVE_H

#include "game.h"
#include <stdbool.h>

/**
 * @brief Save a game to a file.
 */
bool save_to_file (const game_t *state, const char *filename);

/**
 * @brief Load a game from a file into an existing state.
 */
bool load_from_file (game_t *state, const char *filename);

/**
 * @brief Batch execute a sequence of moves or bids from a string.
 *
 * Supports bidding tokens (1H, P, X, XX) and play tokens (N:HA, E:SK).
 * Syntax follows the academic requirements (F21).
 *
 * @param state  Game state to update.
 * @param history_str Space-separated tokens.
 * @return true if ALL moves were successful, false if any failed.
 */
bool save_play_history (game_t *state, const char *history_str);

#endif /* SAVE_H */
