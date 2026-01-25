/**
 * @file player.h
 * @brief Player structure and hand management.
 */

#ifndef PLAYER_H
#define PLAYER_H

#include "type.h"
#include "card.h"

/**
 * @struct player_t
 * @brief Representation of a player, their hand, and their status.
 */
typedef struct player {
    card_t hand[13];       /** Array of cards currently held. */
    int count;             /** Number of cards remaining in hand. */
    direction_t placement; /** Position at the table (NORTH, etc.). */
    bool is_ai;            /** True if the player is controlled by the computer (F10). */
    int score;             /** Current score or points won. */
} player_t;

// ============================================================================
// Fonctions de manipulation des joueurs
// ============================================================================

/**
 * @brief Ajoute une carte à un joueur (bitboard)
 */
void player_add_card(player_t *player, card_t card);

/**
 * @brief Retire une carte d'un joueur (bitboard)
 */
void player_remove_card(player_t *player, card_t card);

/**
 * @brief Vérifie si une main contient une carte
 */
bool player_has_card(const player_t *player, card_t card);

/**
 * @brief Vérifie si une main contient des cartes d'une couleur
 */
bool player_has_color(const player_t *player, color_t color);

#endif /* PLAYER_H */