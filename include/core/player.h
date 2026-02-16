/**
 * @file player.h
 * @brief Player structure and hand management.
 */

#ifndef PLAYER_H
#define PLAYER_H

#include "card.h"
#include "type.h"

/**
 * @struct player_t
 * @brief Representation of a player, their hand, and their status.
 */
typedef struct player {
    hand_t hand;           /** Bitboard representation of cards held. */
    direction_t placement; /** Position at the table (NORTH, etc.). */
    bool is_ai;            /** True if the player is controlled by the computer (F10). */
    int tricks_won;        /** Number of tricks won in current game. */
} player_t;

// ============================================================================
// Player manipulation functions
// ============================================================================

/**
 * @brief Add a card to a player
 */
void player_add_card (player_t *player, card_t card);

/**
 * @brief Remove a card from a player
 */
void player_remove_card (player_t *player, card_t card);

/**
 * @brief Check if a hand contains a card
 */
bool player_has_card (const player_t *player, card_t card);

/**
 * @brief Check if a hand contains cards of a color
 */
bool player_has_color (const player_t *player, color_t color);

#endif /* PLAYER_H */