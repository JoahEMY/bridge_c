/**
 * @file format.h
 * @brief Formatting utilities for Bridge data types (Shared by History,
 * Save/Load, UI).
 */

#ifndef FORMAT_H
#define FORMAT_H

#include "core/card.h"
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
 * @brief Write a hand to a file in standard Bridge-C format.
 * @param f     Open writable FILE
 * @param hand  The hand to format (suits bitboard)
 */
void format_write_hand_to_file (FILE *f, const hand_t *hand);

#endif /* FORMAT_H */
