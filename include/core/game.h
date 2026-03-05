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
 * @enum vulnerability_t
 * @brief Vulnerability state for the current deal (F24).
 */
typedef enum vulnerability
{
  VULN_NONE, /** Neither side vulnerable. */
  VULN_NS,   /** North-South vulnerable. */
  VULN_EW,   /** East-West vulnerable. */
  VULN_ALL   /** Both sides vulnerable. */
} vulnerability_t;

/**
 * @enum game_phase_t
 * @brief Current phase of the game (F24).
 */
typedef enum game_phase
{
  PHASE_BIDDING, /** Auction phase. */
  PHASE_PLAY,    /** Play phase: cards being played. */
  PHASE_FINISHED /** All 13 tricks played. */
} game_phase_t;

/**
 * @struct played_trick_t
 * @brief A completed trick stored for history output (F25).
 */
typedef struct played_trick
{
  card_t cards[4];    /** Cards played, indexed by direction. */
  direction_t winner; /** Who won this trick. */
  direction_t leader; /** Who led (played first) in this trick (F25). */
} played_trick_t;

/** Alias for the current (in-progress) trick — same layout as a completed
 * trick. */
typedef played_trick_t trick_t;

/** Maximum number of bids in a Bridge auction.
 * Worst case: 3 initial passes + 35 calls + 34*(3 passes + X + 3 + XX + 3) + 3
 * final = ~415. 420 covers the theoretical maximum safely. */
#define BRIDGE_MAX_BIDS 420

/**
 * @struct game_t
 * @brief The global state of a Bridge game.
 */
struct game
{
  player_t player_list[4];    /** The four players. */
  direction_t current_player; /** Whose turn it is to play or bid. */
  direction_t dealer;         /** Who dealt this hand. */
  direction_t declarer; /** Declarer of the contract (set after auction). */
  direction_t dummy;    /** The dummy player (partner of declarer). */
  color_t trump;        /** The contract's trump suit. */
  vulnerability_t vulnerability;    /** Vulnerability state (F24). */
  game_phase_t phase;               /** Current game phase. */
  int contract_level;               /** Contract level 1-7. */
  trick_t current_trick;            /** Trick currently on the table. */
  played_trick_t played_tricks[13]; /** Completed tricks for history (F25). */
  int played_trick_count;           /** Number of completed tricks. */
  game_t *history;                  /** Previous state for undo (F13). */
  bid_t bids[BRIDGE_MAX_BIDS];      /** All bids made during auction (F37). */
  int bid_count;                    /** Number of bids in auction. */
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

// ============================================================================
// Setters
// ============================================================================

/**
 * @brief Set the trump suit (called after bidding phase)
 * @param state Game state to update
 * @param trump  Trump suit for this contract
 */
void game_set_trump (game_t *state, color_t trump);

/**
 * @brief Submit a bid during the auction phase (F37).
 *
 * Validates the bid, records it, advances current_player. When the auction
 * ends, sets phase / trump / contract_level / declarer / dummy. In the
 * passed-out case, declarer is set to state->dealer as a sentinel.
 *
 * @param state Game state (must be in PHASE_BIDDING).
 * @param bid   Bid to submit (bidder field overwritten with current_player).
 * @return true if accepted, false if the bid is illegal or phase is wrong.
 */
bool game_add_bid (game_t *state, bid_t bid);

// ============================================================================
// Getters
// ============================================================================

/**
 * @brief Get the current player
 */
direction_t game_get_current_player (const game_t *state);

/**
 * @brief Get the trump suit
 */
color_t game_get_trump (const game_t *state);

/**
 * @brief Get a player's hand
 */
const hand_t *game_get_hand (const game_t *state, direction_t player);

/**
 * @brief Get the current trick
 */
const trick_t *game_get_current_trick (const game_t *state);

/**
 * @brief Get the number of tricks won by a player
 */
int game_get_tricks_won (const game_t *state, direction_t player);

/**
 * @brief Get the array of completed tricks (for AI and history)
 * @param state  Game state
 * @param count  Output: number of completed tricks (can be NULL)
 * @return       Pointer to the played_tricks array (read-only)
 */
const played_trick_t *game_get_played_tricks (const game_t *state, int *count);

/**
 * @brief Get the full bid history (read-only).
 * @param state  Game state.
 * @param count  Output: number of bids made so far (can be NULL).
 * @return       Pointer to the internal bids array.
 */
const bid_t *game_get_bids (const game_t *state, int *count);

// ============================================================================
// Hand Helpers
// ============================================================================

/**
 * @brief Call a function for each card in a hand
 * @param hand     Hand to iterate over
 * @param callback Function called with each card
 */
void hand_foreach (const hand_t *hand, void (*callback) (card_t));

// ============================================================================
// Undo / Redo (F13)
// ============================================================================

/**
 * @brief Undo the last move
 * @return true if undo was possible, false otherwise
 */
bool game_undo (game_t **state);

/**
 * @brief Redo the last undone move
 * @return true if redo was possible, false otherwise
 */
bool game_redo (game_t **state);

// ============================================================================
// Persistence (F21)
// ============================================================================

/**
 * @brief Load a game from a save file
 * @param filename Path to the save file
 * @return Pointer to loaded game_t, or NULL on failure
 * @note Caller must call game_free() when done
 */
game_t *game_load (const char *filename);

/**
 * @brief Save a game to a file
 * @param state Game to save
 * @param filename Path to the save file
 * @return true on success, false on failure
 */
bool game_save (const game_t *state, const char *filename);

#endif // GAME_H
