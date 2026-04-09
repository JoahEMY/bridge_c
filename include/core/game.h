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
 * @struct settings_t
 * @brief Global game engine settings (F23).
 */
typedef struct settings
{
  bool debug;                  /** Enable debug mode. */
  unsigned int random_seed;    /** Seed for RNG. */
  int turns_limit;             /** Maximum turns. */
  int ai_time;                 /** AI thinking time. */
  ai_mode_t ai_mode;           /** AI strategy. */
  char shuffle_algo[32];       /** Shuffle algorithm (F7) e.g., "naive" or
                                  "fisher-yates" */
  int ai_expecti_depth;        /** ExpectiMinimax search depth (F32). */
  int ai_pimc_samples;         /** Number of PIMC samples (F35). */
  char ai_expecti_scoring[32]; /** ExpectiMinimax scoring function (F31). */
  bool blitz;                  /** Enable blitz mode (time limit per turn). */
} settings_t;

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

typedef void (*phase_changed_cb) (game_phase_t old_phase,
                                  game_phase_t new_phase, void *userdata);

/**
 * @struct game_t
 * @brief The global state of a Bridge game.
 */
struct game
{
  char *name;

  /* --- Players & Rotation --- */
  player_t player_list[4];    /**< The four physical players. */
  direction_t current_player; /**< Whose turn it is (bid or play). */
  direction_t dealer;         /**< Who dealt this hand. */
  direction_t me_absolute;    /**< Absolute position used for the network */

  /* --- Global Context & Phase --- */
  game_phase_t phase;               /**< Current game phase (F24). */
  phase_changed_cb on_phase_change; /**< Callback function to change phase */
  void *phase_change_data;       /**< Data for the phase callback function */
  vulnerability_t vulnerability; /**< Vulnerability state (F24). */
  settings_t settings;           /**< Global engine settings (F23). */

  /* --- Auction (Bidding) --- */
  bid_t bids[BRIDGE_MAX_BIDS]; /**< All bids made during auction (F37). */
  int bid_count;               /**< Number of bids in auction. */

  /* --- Contract & Setup --- */
  color_t trump;           /**< The contract's trump suit. */
  int contract_level;      /**< Contract level 1-7. */
  direction_t declarer;    /**< Declarer (set after auction). */
  direction_t dummy;       /**< The dummy (partner of declarer). */
  hand_t initial_hands[4]; /**< Snapshot of hands after dealing (F25). */

  /* --- Play Phase (Tricks) --- */
  trick_t current_trick;            /**< Trick currently on the table. */
  played_trick_t played_tricks[13]; /**< Completed tricks for history (F25). */
  int played_trick_count;           /**< Number of completed tricks. */

  /* --- History & Undo/Redo --- */
  game_t *history; /**< Previous state for undo (F13). */
  game_t *future;  /**< Next state for redo (F13). */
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

void free_undo (game_t *state);
void free_redo (game_t *state);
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
 * @struct score_result_t
 * @brief Detailed Bridge scoring breakdown for one deal.
 */
typedef struct score_result
{
  int tricks_made;   /**< Total tricks won by declarer's side. */
  int tricks_needed; /**< 6 + contract_level. */
  int overtricks;    /**< tricks_made - tricks_needed (can be negative). */

  int below_the_line;  /**< Contract trick points (toward game). */
  int overtrick_bonus; /**< Overtrick points. */
  int undertrick_pen;  /**< Penalty points for undertricks (positive value). */
  int slam_bonus;      /**< Small/Grand slam bonus. */
  int insult_bonus;    /**< 50 for making a doubled/redoubled contract. */
  int game_bonus;      /**< 300 (not-vul) or 500 (vul) if contract ≥ game. */
  int partscore_bonus; /**< 50 if contract made but below game level. */

  int declarer_total; /**< Net score for declarer's side (can be negative). */
} score_result_t;

/**
 * @brief Calculate the full Bridge score for the current deal.
 *
 * Implements standard duplicate Bridge scoring:
 * - Contract trick points (below the line)
 * - Overtrick / undertrick scoring (doubled / redoubled / vulnerable)
 * - Slam bonuses (small slam, grand slam)
 * - Game / partscore bonuses
 * - Insult bonus (making doubled/redoubled contracts)
 *
 * @param state  Game state (must have a valid contract and trick counts).
 * @return Detailed score breakdown. declarer_total > 0 means declarer wins.
 */
score_result_t game_calculate_score (const game_t *state);

/**
 * @brief Convenience: return declarer's net score as a single int.
 */
int game_get_declarer_score (const game_t *state);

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

void set_game_phase (game_t *g, game_phase_t new_phase);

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
 * @brief Save a snapshot of the current state before mutation.
 *
 * Allocates a copy of *state, pushes it onto the history chain,
 * and clears the future chain (a new move invalidates redo).
 *
 * @param state  Double pointer to game (history is updated in-place).
 */
void game_push_state (game_t *state);

/**
 * @brief Undo the last move (F13).
 *
 * Walks back through the history chain, skipping states where
 * current_player is AI, until reaching a human player's turn.
 *
 * @param state  pointer to game (updated to previous state).
 * @return true if undo was possible, false otherwise.
 */
bool game_undo (game_t *state);

/**
 * @brief Redo the last undone move (F13).
 *
 * Walks forward through the future chain, skipping states where
 * current_player is AI, until reaching a human player's turn.
 *
 * @param state  pointer to game (updated to next state).
 * @return true if redo was possible, false otherwise.
 */
bool game_redo (game_t *state);

#endif // GAME_H
