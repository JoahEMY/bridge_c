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
 * @struct trick_t
 * @brief Represents a single trick (pli) being played.
 */
typedef struct trick
{
  card_t cards[4]; /** Cards played indexed by direction (NORTH=0, EAST=1,
                      SOUTH=2, WEST=3). */
} trick_t;

/**
 * @enum bid_type_t
 * @brief Type of bid action.
 */
typedef enum bid_type
{
  BID_PASS,
  BID_CALL,
  BID_DOUBLE,
  BID_REDOUBLE
} bid_type_t;

/**
 * @struct bid_t
 * @brief Represents a single bid during the auction phase (F37).
 */
typedef struct bid
{
  direction_t bidder; /** Who made this bid. */
  bid_type_t type;    /** Type of bid (PASS/CALL/DOUBLE/REDOUBLE). */
  int level; /** Bid level 1-7 (tricks above 6), 0 for PASS/DOUBLE/REDOUBLE. */
  color_t
      strain; /** Trump suit or NO_TRUMP, unused for PASS/DOUBLE/REDOUBLE. */
} bid_t;

/**
 * @struct game_t
 * @brief The global state of a Bridge game.
 */
struct game
{
  player_t player_list[4];    /** The four players. */
  direction_t current_player; /** Whose turn it is to play or bid. */
  direction_t dummy;          /** The dummy player whose cards are laid down. */
  color_t trump;              /** The contract's trump suit. */
  trick_t current_trick;      /** State of the trick currently on the table. */
  game_t
      *history; /** Pointer to the previous game state for Undo/Redo (F13). */
  bid_t bids[128]; /** All bids made during auction (F37). */
  int bid_count;   /** Number of bids in auction. */
};

// ============================================================================
// Game Management Functions
// ============================================================================

/**
 * @brief Initialize a new game (stack allocation)
 * @param state Pointer to pre-allocated game_t structure
 */
void game_init (game_t *state);

/**
 * @brief Create a new game (heap allocation)
 * @return Pointer to newly allocated game_t, or NULL on allocation failure
 * @note Caller must call game_free() when done
 */
game_t *game_new (void);

/**
 * @brief Free a game created with game_new()
 * @param state Pointer to game to free (can be NULL)
 * @note Also frees history chain if present (F13)
 */
void game_free (game_t *state);

/**
 * @brief Deal 52 cards to 4 players (Fisher-Yates shuffle)
 * @param state Pointer to game state
 */
void game_deal (game_t *state);

/**
 * @brief Check if a move (playing a card) is legal
 */
bool game_is_legal_move (const game_t *state, direction_t player, card_t card);

/**
 * @brief Play a card
 * @return true if the move was played, false otherwise
 */
bool game_play_card (game_t *state, direction_t player, card_t card);

/**
 * @brief Determine the winner of the current trick
 */
direction_t game_trick_winner (const game_t *state);

/**
 * @brief Check if the game is finished
 */
bool game_is_finished (const game_t *state);

/**
 * @brief Calculate the final score
 */
int game_calculate_score (const game_t *state);

/**
 * @brief Get the partner of a player
 */
direction_t get_partner (direction_t player);

/**
 * @brief Get the next player in clockwise rotation
 */
direction_t get_next_player (direction_t player);

#endif // GAME_H
