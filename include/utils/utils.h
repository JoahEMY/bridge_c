/**
 * @file utils.h
 * @brief Utilities for CLI UI, including string conversion and printing
 * formats.
 */

#ifndef UTILS_H
#define UTILS_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "core/card.h"
#include "core/game.h"
#include "core/player.h"
#include "core/type.h"

// ============================================================================
// CLI
// ============================================================================

/** * @brief Global pointers for card suit symbols.
 * These are initialized as ASCII strings ("C", "D", "H", "S")
 * and can be upgraded to UTF-8 symbols by init_symbols().
 */
extern const char *S_CLUB;
extern const char *S_DIAMOND;
extern const char *S_HEART;
extern const char *S_SPADE;

/**
 * @brief Checks if the current terminal environment supports UTF-8 encoding.
 * @return 1 if UTF-8 is supported via environment variables (LANG/LC_ALL), 0
 * otherwise.
 */
int support_utf8 (void);

/**
 * @brief Detects terminal capabilities and sets global suit symbols
 * accordingly. Must be called once at the start of the program.
 */
void init_symbols (config_info_t *config);

/* --- String Conversion Utilities --- */

/**
 * @brief Converts a player's direction enum to a human-readable string.
 * @param direction The direction (NORTH, SOUTH, etc.)
 * @return A string representation (e.g., "North").
 */
char *direction_to_string (direction_t direction);

/**
 * @brief Returns the symbol associated with a card suit.
 * @param color The suit enum (CLUB, DIAMOND, etc.)
 * @return A pointer to the global suit string (ASCII or UTF-8).
 */
const char *color_to_string (color_t color);

/**
 * @brief Converts a card value enum to its face value string.
 * @param value The value enum (TWO, JACK, ACE, etc.)
 * @return A string representation (e.g., "10", "J", "A").
 */
char *value_to_string (value_t value);

char *bid_to_string (bid_t bid);

/* --- Display Utilities --- */

/**
 * @brief Prints a full hand of cards to stdout, grouped by suit.
 * @param hand The bitfield-based hand structure to display.
 */
void print_hand (hand_t hand);

/**
 * @brief Prints a single card (value + suit symbol) to stdout.
 * @param card The card structure to display.
 */
void print_card (card_t card);

/* --- Input Parsing --- */

/**
 * @brief Parses a user input string into a card structure.
 * Expected format: [Value][Suit] (e.g., "10H", "AS", "2C").
 * @param play The raw input string from the shell.
 * @param played_card Pointer to the card structure where the result will be
 * stored.
 * @return 1 if parsing succeeded, 0 if the format is invalid.
 */
int parse_card (char *play, card_t *played_card, config_info_t *config);

/**
 * @brief Parses a bid string like "1H", "7NT", "3D".
 * @return 1 if valid, 0 otherwise.
 */
int parse_bid (char *str, int *level, color_t *strain, config_info_t *config);

/**
 * @brief Tokenizes a string line into an argument vector.
 * @param line The string to tokenize.
 * @param argv Array where the pointers to the tokens will be stored.
 * @param separator The delimeter string
 * @param config The cli config
 * @return Number of arguments parsed.
 */
int tokenize (char *line, char **argv, const char *separator,
              config_info_t *config);

// ============================================================================
// GUI
// ============================================================================

#define SIGNAL_BID_MADE "bid-made"
#define SIGNAL_CARD_PLAYED "card-played"

card_t *get_card_list_from_hand (hand_t hand, config_info_t *config);

char *get_suit_full_name (color_t color);

GtkWidget *create_card_from_png (const char *suit, const char *value,
                                 config_info_t *config);

void clear_container (GtkWidget *container);

// ============================================================================
// NETWORK
// ============================================================================

void parse_join_address (const char *input, config_info_t *config);

direction_t get_relative_position (direction_t target_abs, direction_t me_abs);

const char *relative_direction_to_string (direction_t relative_pos);

#endif // UTILS_H
