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

#endif /* PLAYER_H */