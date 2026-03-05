/**
 * @file history.h
 * @brief Write the [history] section of a save file (F25).
 *
 * The history section contains:
 *   - Initial state: contract header + compass hand diagram
 *   - Play: bidding sequence then trick-by-trick
 *   - Final score
 */

#ifndef HISTORY_H
#define HISTORY_H

#include "game.h"
#include <stdio.h>

/**
 * @brief Write the full [history] section to an open file,
 *        including the opening "[history]" tag.
 * @param f          Open writable FILE
 * @param state      Current game state
 * @param deal_num   Deal number (0-based)
 */
void history_write (FILE *f, const game_t *state, int deal_num);

#endif /* HISTORY_H */
