/**
 * @file card.h
 * @brief Card structure and related definitions.
 */

#ifndef CARD_H
#define CARD_H

#include "type.h"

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

// /**
//  * @brief Représentation d'une couleur en bitboard (13 bits utiles)
//  * Bit 0 = 2, Bit 1 = 3 ... Bit 12 = As
//  */
// typedef uint16_t suit_bitboard_t;

// /**
//  * @brief Main d'un joueur en bitboards (optimisé pour l'IA)
//  */
// typedef struct {
//     suit_bitboard_t spades;
//     suit_bitboard_t hearts;
//     suit_bitboard_t diamonds;
//     suit_bitboard_t clubs;
// } player_t;

// ============================================================================
// Fonctions de manipulation de cartes
// ============================================================================

/**
 * @brief Crée une carte à partir de sa couleur et valeur
 */
card_t card_create (color_t color, value_t value);

// /**
//  * @brief Convertit une carte en représentation bitboard
//  */
// suit_bitboard_t card_to_bit(value_t value);
typedef struct
/**
 * @brief Retourne le nom de la couleur (pour affichage)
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