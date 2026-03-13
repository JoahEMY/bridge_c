/**
 * @file format.h
 * @brief Formatting utilities for Bridge data types (Shared by History,
 * Save/Load, UI).
 */

#ifndef FORMAT_H
#define FORMAT_H

#include "core/card.h"
#include "core/game.h"
#include <stdio.h>

/** Value → short string: "A","K","Q","J","10","9",...,"2" */
const char *card_val_to_str (value_t v);

/** Color → single char: 'S','H','D','C' */
char card_color_to_char (color_t c);

/** Vulnerability → "None Vuln" / "NS Vuln" / "EW Vuln" / "All Vuln" */
const char *vuln_to_str (vulnerability_t v);

/** Trump color → "NT","S","H","D","C" */
const char *trump_to_str (color_t trump);

/** Direction → first letter: 'N','E','S','W' */
char dir_to_char (direction_t d);

/** Direction → full name: "North", "East", etc. */
const char *dir_to_str (direction_t d);

/**
 * @brief Write cards of a suit to a buffer
 */
void format_suit_to_str (char *buf, size_t size, suit_bitboard_t bb);

/**
 * @brief Write an entire hand to a file (vertical format)
 */
void format_write_hand_to_file (FILE *f, const hand_t *hand);

/**
 * @brief Write 4 hands in a Compass layout (North top, West/East middle, South
 * bottom)
 */
void format_compass_hands (FILE *f, const hand_t hands[4]);

/**
 * @brief Write the exact 14-line integrated history diagram (F25)
 */
void format_integrated_diagram (FILE *f, const game_t *state, int deal_num);

#endif /* FORMAT_H */
