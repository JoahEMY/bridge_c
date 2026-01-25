/**
 * @file game.h
 * @brief Core game logic and state management for Bridge.
 * @details This file manages the game state, bidding, and the move history.
 */

#ifndef GAME_H
#define GAME_H

#include "card.h"
#include "player.h"
#include "type.h"

/* Forward declaration for the recursive history pointer */
typedef struct game game_t;

/**
 * @struct fold_t
 * @brief Represents a single trick (pli) being played.
 */
typedef struct fold {
    card_t placed_card[4]; /** Cards played in the current trick. */
    card_t best_card;      /** The card currently winning the trick. */
    direction_t winner;    /** Direction of the player winning the trick. */
} fold_t;

/**
 * @struct bid_t
 * @brief Represents a bid during the auction phase (F37).
 */
typedef struct bid {
    int amount;    /** Number of tricks bid (1-7). */
    color_t color; /** Trump suit chosen for the bid. */
} bid_t;

/**
 * @struct game_t
 * @brief The global state of a Bridge game.
 */
struct game {
    player_t player_list[4];    /** The four players. */
    direction_t current_player; /** Whose turn it is to play or bid. */
    direction_t dummy;          /** The dummy player (le mort) whose cards are visible. */
    color_t trump;              /** The contract's trump suit. */
    fold_t current_fold;        /** State of the trick currently on the table. */
    game_t *history;            /** Pointer to the previous game state for Undo/Redo. */
    bid_t bidding_state;        /** Current highest bid in the auction. */
};

#endif /* GAME_H */