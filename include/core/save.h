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

#endif /* SAVE_H */
