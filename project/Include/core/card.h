/**
 * @file card.h
 * @brief Définitions des structures et types pour les cartes de Bridge
 */

#ifndef CARD_H
#define CARD_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Direction des joueurs autour de la table
 */
typedef enum {
    NORTH = 0,
    EAST  = 1,
    SOUTH = 2,
    WEST  = 3
} direction_t;

/**
 * @brief Valeurs des cartes (2-As)
 */
typedef enum {
    TWO = 2,
    THREE,
    FOUR,
    FIVE,
    SIX,
    SEVEN,
    EIGHT,
    NINE,
    TEN,
    JACK,
    QUEEN,
    KING,
    ACE
} value_t;

/**
 * @brief Couleurs des cartes
 */
typedef enum {
    CLUB = 0,      // Trèfle
    DIAMOND,       // Carreau
    HEART,         // Cœur
    SPADE,         // Pique
    NO_TRUMP       // Sans-Atout (pour les enchères uniquement)
} color_t;

/**
 * @brief Représentation d'une carte
 */
typedef struct {
    color_t color;
    value_t value;
} card_t;

/**
 * @brief Représentation d'une couleur en bitboard (13 bits utiles)
 * Bit 0 = 2, Bit 1 = 3 ... Bit 12 = As
 */
typedef uint16_t suit_bitboard_t;

/**
 * @brief Main d'un joueur en bitboards (optimisé pour l'IA)
 */
typedef struct {
    suit_bitboard_t spades;
    suit_bitboard_t hearts;
    suit_bitboard_t diamonds;
    suit_bitboard_t clubs;
} hand_t;

// ============================================================================
// Fonctions de manipulation de cartes
// ============================================================================

/**
 * @brief Crée une carte à partir de sa couleur et valeur
 */
card_t card_create(color_t color, value_t value);

/**
 * @brief Convertit une carte en représentation bitboard
 */
suit_bitboard_t card_to_bit(value_t value);

/**
 * @brief Ajoute une carte à une main (bitboard)
 */
void hand_add_card(hand_t *hand, card_t card);

/**
 * @brief Retire une carte d'une main (bitboard)
 */
void hand_remove_card(hand_t *hand, card_t card);

/**
 * @brief Vérifie si une main contient une carte
 */
bool hand_has_card(const hand_t *hand, card_t card);

/**
 * @brief Vérifie si une main contient des cartes d'une couleur
 */
bool hand_has_color(const hand_t *hand, color_t color);

/**
 * @brief Compte le nombre de cartes dans une main
 */
int hand_count(const hand_t *hand);

/**
 * @brief Initialise une main vide
 */
void hand_init(hand_t *hand);

/**
 * @brief Retourne le nom de la couleur (pour affichage)
 */
const char* color_to_string(color_t color);

/**
 * @brief Retourne le caractère de la valeur (pour affichage)
 */
char value_to_char(value_t value);

#endif // CARD_H
