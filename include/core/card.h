/**
 * @file card.h
 * @brief Card structure and related definitions.
 */

#ifndef CARD_H
#define CARD_H

#include "type.h"
#include <stdint.h>

/**
 * @struct card_t
 * @brief Representation of a single playing card.
 */
typedef struct card
{
  color_t color;
  value_t value;
  int id; /** Unique identifier (0-51) for fast indexing (color * 13 +
             (value-2)). */
} card_t;

/**
 * @brief Bitboard representation of a suit (13 useful bits)
 * Bit 0 = 2, Bit 1 = 3 ... Bit 12 = Ace
 */
typedef uint16_t suit_bitboard_t;

/**
 * @brief Hand of cards in bitboards (optimized for AI)
 * Index: CLUB=0, DIAMOND=1, HEART=2, SPADE=3
 */
typedef struct hand
{
  suit_bitboard_t suits[4];
} hand_t;

// ============================================================================
// Fonctions de manipulation de cartes
// ============================================================================

/**
 * @brief Crée une carte à partir de sa couleur et valeur
 */
card_t card_create (color_t color, value_t value);

/**
 * @brief Convertit une valeur de carte en bit pour bitboard
 */
suit_bitboard_t card_to_bit (value_t value);

// ============================================================================
// Hand manipulation functions (bitboards)
// ============================================================================

/**
 * @brief Initialize an empty hand
 */
void hand_init (hand_t *hand);

/**
 * @brief Add a card to a hand
 */
void hand_add_card (hand_t *hand, card_t card);

/**
 * @brief Remove a card from a hand
 */
void hand_remove_card (hand_t *hand, card_t card);

/**
 * @brief Check if a hand contains a specific card
 */
bool hand_has_card (const hand_t *hand, card_t card);

/**
 * @brief Check if a hand contains cards of a color
 */
bool hand_has_color (const hand_t *hand, color_t color);

/**
 * @brief Count the number of cards in a hand
 */
int hand_count (const hand_t *hand);

// ============================================================================
// Display
// ============================================================================

/**
 * @brief Return the name of the color (for display)
 */
const char *color_to_string (color_t color);

/**
 * @brief Retourne le caractère de la valeur (pour affichage)
 */
char value_to_char (value_t value);

/**
 * @brief Look at the value and the color of 2 card
 */

bool is_equal (card_t card1, card_t card2);

/**
 * @brief compare 2 card value, for hand sorting
 */

bool value_is_superior (card_t card1, card_t card2);

/**
 * @brief compare 2 card, for fold deciding
 */

bool best_card (card_t card1, card_t card2, color_t trump);

#endif // CARD_H