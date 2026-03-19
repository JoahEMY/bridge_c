/**
 * @file game.c
 * @brief Implementation of Bridge game logic (F11)
 */

#include "core/game.h"
#include "core/bidding.h"
#include "core/card.h"
#include "core/player.h"
#include "core/random.h"
#include "core/save.h"
#include "core/sort.h"
#include <stdio.h>
#include <stdlib.h>

// ============================================================================
// Utilities
// ============================================================================

/**
 * @brief Returns the partner of a given player
 * @param player The player's direction
 * @return The partner's direction (opposite player)
 *
 * In Bridge, partners are across from each other:
 * NORTH ↔ SOUTH, EAST ↔ WEST
 */
direction_t
get_partner (direction_t player)
{
  return (direction_t)((player + 2) % 4);
}

/**
 * @brief Returns the next player in clockwise rotation
 * @param player The current player's direction
 * @return The next player's direction
 *
 * Rotation order: NORTH → EAST → SOUTH → WEST → NORTH
 */
direction_t
get_next_player (direction_t player)
{
  return (direction_t)((player + 1) % 4);
}

// ============================================================================
// Initialization
// ============================================================================

/**
 * @brief Initializes a new Bridge game
 * @param state Pointer to the game state to initialize
 *
 * Sets up a fresh game with:
 * - 4 players with empty hands
 * - NORTH as starting player
 * - No trump by default
 * - Empty current trick
 * - No history (undo/redo)
 */
void
game_init (game_t *state)
{
  // Initialize all 4 players
  for (int i = 0; i < 4; i++)
    {
      hand_init (&state->player_list[i].hand);
      state->player_list[i].placement = (direction_t)i;
      state->player_list[i].is_ai = false;
      state->player_list[i].tricks_won = 0;
    }

  // Game state defaults
  state->current_player = NORTH;
  state->dealer = NORTH;
  state->dummy = NORTH;
  state->trump = 0;
  state->vulnerability = VULN_NONE;
  state->phase = PHASE_BIDDING;
  state->contract_level = 0;

  // Empty current trick (mark cards as invalid)
  for (int i = 0; i < 4; i++)
    state->current_trick.cards[i].id = -1;
  state->current_trick.leader = NORTH; /* overwritten on first card */
  state->current_trick.winner = NORTH; /* overwritten when trick completes */

  // No completed tricks yet (F25)
  state->played_trick_count = 0;

  // No undo history
  state->history = NULL;
  state->future = NULL;

  // Empty auction (F37)
  state->bid_count = 0;

  /* Default settings */
  state->settings.debug = false;
  state->settings.random_seed = 0;
  state->settings.turns_limit = 52;
  state->settings.ai_time = 2;
  state->settings.ai_mode = AI_EXPECTIMINIMAX;
}

/**
 * @brief Create a new game on the heap
 * @return Pointer to allocated game, or NULL on failure
 */
game_t *
game_new (void)
{
  game_t *state = (game_t *)malloc (sizeof (game_t));
  if (!state)
    return NULL;

  game_init (state);
  return state;
}

/**
 * @brief Free a heap-allocated game
 * @param state Game to free (NULL-safe)
 * @note Frees history chain recursively when F13 implemented
 */
void
game_free (game_t *state)
{
  if (!state)
    return;

  /* Free the undo (history) chain */
  game_t *h = state->history;
  while (h)
    {
      game_t *prev = h->history;
      /* Break links to avoid double-free when chains reference each other */
      h->history = NULL;
      h->future = NULL;
      free (h);
      h = prev;
    }

  /* Free the redo (future) chain */
  game_t *f = state->future;
  while (f)
    {
      game_t *next = f->future;
      f->history = NULL;
      f->future = NULL;
      free (f);
      f = next;
    }

  free (state);
}

// ============================================================================
// Distribution (Fisher-Yates)
// ============================================================================

/**
 * @brief Distributes 52 cards to 4 players using Fisher-Yates shuffle
 * @param state Pointer to the game state
 *
 * Creates a full deck, shuffles it using the Fisher-Yates algorithm (F7),
 * and distributes 13 cards to each player in rotation.
 * Players must already be initialized via game_init().
 */
void
game_deal (game_t *state)
{
  // Create full deck (52 cards: 4 suits × 13 values)
  card_t deck[52];
  int idx = 0;

  for (int c = CLUB; c <= SPADE; c++)
    {
      for (int v = TWO; v <= ACE; v++)
        {
          deck[idx++] = card_create ((color_t)c, (value_t)v);
        }
    }

  // Shuffle deck using Fisher-Yates (F7)
  if (state->settings.random_seed == 0)
    {
      state->settings.random_seed = random_init (0);
    }
  fisher_yates_shuffle (deck, state->settings.random_seed);

  // Distribute cards to players (13 each, rotating)
  for (int i = 0; i < 52; i++)
    {
      direction_t player = (direction_t)(i % 4);
      player_add_card (&state->player_list[player], deck[i]);
    }

  // Snapshot initial hands for F25
  for (int i = 0; i < 4; i++)
    {
      state->initial_hands[i] = state->player_list[i].hand;
    }
}

// ============================================================================
// Move Validation
// ============================================================================

/**
 * @brief Validates if a move is legal according to Bridge rules
 * @param state Current game state
 * @param player Player attempting to play
 * @param card Card being played
 * @return true if the move is legal, false otherwise
 *
 * Validation rules:
 * 1. Must be the player's turn
 * 2. Player must have the card in hand
 * 3. Follow suit: must play same color as lead card if possible
 */
bool
game_is_legal_move (const game_t *state, direction_t player, card_t card)
{
  // 1. Must be player's turn
  if (player != state->current_player)
    return false;

  // 2. Must have the card
  if (!player_has_card (&state->player_list[player], card))
    return false;

  // 3. Follow suit rule
  // Find lead card (first card played in trick)
  card_t lead_card;
  lead_card.id = -1; // Invalid marker

  for (int i = 0; i < 4; i++)
    {
      if (state->current_trick.cards[i].id != -1)
        {
          lead_card = state->current_trick.cards[i];
          break;
        }
    }

  // If first card of trick, always legal
  if (lead_card.id == -1)
    return true;

  // Must follow suit if possible
  if (card.color != lead_card.color)
    {
      // Can only play different color if don't have lead color
      return !player_has_color (&state->player_list[player], lead_card.color);
    }

  return true;
}

// ============================================================================
// Play a Card
// ============================================================================

/**
 * @brief Plays a card and updates game state
 * @param state Current game state
 * @param player Player playing the card
 * @param card Card being played
 * @return true if card was played successfully, false if illegal move
 *
 */
bool
game_play_card (game_t *state, direction_t player, card_t card)
{
  // 1. Validate move
  if (!game_is_legal_move (state, player, card))
    return false;

  // 1b. Snapshot state before mutation (F13)
  game_push_state (state);

  // 2. Remove card from hand
  player_remove_card (&state->player_list[player], card);

  // 3. Count cards already in the trick (one loop does two jobs)
  int cards_in_trick = 0;
  for (int i = 0; i < 4; i++)
    if (state->current_trick.cards[i].id != -1)
      cards_in_trick++;

  // 4. First card of trick → record leader directly on current_trick (F25)
  if (cards_in_trick == 0)
    state->current_trick.leader = player;

  // 5. Add card to trick
  state->current_trick.cards[player] = card;

  // 6. Trick complete when 4th card is played
  if (cards_in_trick == 3)
    {
      direction_t winner = game_trick_winner (state);
      state->player_list[winner].tricks_won++;

      // Copy whole struct then set winner (F25) — no manual card loop
      if (state->played_trick_count < 13)
        {
          state->played_tricks[state->played_trick_count]
              = state->current_trick;
          state->played_tricks[state->played_trick_count].winner = winner;
          state->played_trick_count++;
        }

      // Clear trick for next one
      for (int i = 0; i < 4; i++)
        state->current_trick.cards[i].id = -1;

      state->current_player = winner;

      if (state->played_trick_count == 13)
        state->phase = PHASE_FINISHED;
    }
  else
    {
      state->current_player = get_next_player (player);
    }

  return true;
}

// ============================================================================
// Determine Trick Winner
// ============================================================================

/**
 * @brief Determines the winner of the current trick
 * @param state Current game state
 * @return Direction of the player who won the trick
 *
 * Compares all 4 cards in the current trick using card_best()
 * from card.c, which implements Bridge rules (trump precedence,
 * higher value in same suit, lead card wins if different suits).
 */
direction_t
game_trick_winner (const game_t *state)
{
  // Leader already recorded in current_trick — no scan needed
  direction_t lead_player = state->current_trick.leader;

  card_t winning_card = state->current_trick.cards[lead_player];
  direction_t winner = lead_player;

  for (int i = 0; i < 4; i++)
    {
      if ((direction_t)i == lead_player)
        continue;
      if (state->current_trick.cards[i].id == -1)
        continue;
      if (!card_best (winning_card, state->current_trick.cards[i],
                      state->trump))
        {
          winning_card = state->current_trick.cards[i];
          winner = (direction_t)i;
        }
    }

  return winner;
}

// ============================================================================
// Game State
// ============================================================================

/**
 * @brief Checks if the game is finished
 * @param state Current game state
 * @return true if all players have no cards left, false otherwise
 *
 * A Bridge game ends when all 13 tricks have been played,
 * which means all players have empty hands.
 */
bool
game_is_finished (const game_t *state)
{
  return state->phase == PHASE_FINISHED;
}

/**
 * @brief Calculates the score for a team
 * @param state Current game state
 * @return Score for North-South team (simplified for F11)
 *
 * F11 simplified version: returns tricks won by NS team.
 * Full Bridge scoring (contract, vulnerability, bonuses)
 * will be implemented later with bidding system (F37).
 */
int
game_calculate_score (const game_t *state)
{
  // TODO change this to the real scoring system but keep the tricks tracker
  // somewhere else Full scoring requires contract, vulnerability, overtricks,
  // etc.
  return state->player_list[NORTH].tricks_won
         + state->player_list[SOUTH].tricks_won;
}

// ============================================================================
// Setters
// ============================================================================

/**
 * @brief Set the trump suit for the current contract
 * @param state Game state to update
 * @param trump  Trump suit chosen during bidding
 */
void
game_set_trump (game_t *state, color_t trump)
{
  state->trump = trump;
}

// ============================================================================
// Getters
// ============================================================================

direction_t
game_get_current_player (const game_t *state)
{
  return state->current_player;
}

color_t
game_get_trump (const game_t *state)
{
  return state->trump;
}

const hand_t *
game_get_hand (const game_t *state, direction_t player)
{
  return &state->player_list[player].hand;
}

const trick_t *
game_get_current_trick (const game_t *state)
{
  return &state->current_trick;
}

int
game_get_tricks_won (const game_t *state, direction_t player)
{
  return state->player_list[player].tricks_won;
}

const played_trick_t *
game_get_played_tricks (const game_t *state, int *count)
{
  if (count)
    *count = state->played_trick_count;
  return state->played_tricks;
}

// ============================================================================
// Bidding Orchestration (F37)
// ============================================================================

/**
 * @brief Submit a bid during the auction phase.
 *
 * Validates the bid, records it, advances current_player. When
 * bidding_is_over() triggers, extracts the contract and updates
 * phase / trump / contract_level / declarer / dummy / current_player.
 *
 * Passed-out convention: declarer = dealer (meaningful sentinel for F25).
 */
bool
game_add_bid (game_t *state, bid_t bid)
{
  if (state->phase != PHASE_BIDDING)
    {
      fprintf (stderr, "ERROR : not bidding phase\n");
      return false;
    }

  if (state->bid_count >= BRIDGE_MAX_BIDS)
    {
      fprintf (stderr, "ERROR : max bid exceded\n");
      return false;
    }

  bid.bidder = state->current_player;
  if (!bidding_is_valid (state->bids, state->bid_count, bid))
    {
      fprintf (stderr, "ERROR : bid invalid\n");
      return false;
    }

  // Snapshot state before mutation (F13)
  game_push_state (state);

  state->bids[state->bid_count++] = bid;
  state->current_player = get_next_player (state->current_player);

  if (bidding_is_over (state->bids, state->bid_count))
    {
      contract_t c = bidding_get_contract (state->bids, state->bid_count);

      if (c.passed_out)
        {
          /* 4 passes: no contract. Use dealer as sentinel for history (F25). */
          state->declarer = state->dealer;
          state->phase = PHASE_FINISHED;
        }
      else
        {
          state->trump = c.strain;
          state->contract_level = c.level;
          state->declarer = c.declarer;
          state->dummy = get_partner (c.declarer);
          /* First lead = player left of declarer (clockwise) */
          state->current_player = get_next_player (c.declarer);
          state->phase = PHASE_PLAY;
        }
    }

  return true;
}

const bid_t *
game_get_bids (const game_t *state, int *count)
{
  if (count)
    *count = state->bid_count;
  return state->bids;
}

// ============================================================================
// Hand Helpers
// ============================================================================

/**
 * @brief Call a function for each card in a hand
 * @param hand     Hand to iterate over
 * @param callback Function called with each card
 * @note  No allocation — preferred for AI/performance paths and can be used
 * for display with print function
 */
void
hand_foreach (const hand_t *hand, void (*callback) (card_t))
{
  for (int c = CLUB; c <= SPADE; c++)
    for (int v = TWO; v <= ACE; v++)
      if (hand->suits[c] & (suit_bitboard_t)(1 << (v - 2)))
        callback (card_create ((color_t)c, (value_t)v));
}

// ============================================================================
// Undo / Redo (F13)
// ============================================================================

/**
 * @brief Free the entire future (redo) chain from a given node.
 */
static void
free_future_chain (game_t *node)
{
  game_t *f = node;
  while (f)
    {
      game_t *next = f->future;
      f->history = NULL;
      f->future = NULL;
      free (f);
      f = next;
    }
}

void
game_push_state (game_t *state)
{
  if (!state)
    return;

  /* Allocate a snapshot and copy the current state into it */
  game_t *snapshot = (game_t *)malloc (sizeof (game_t));
  if (!snapshot)
    return; /* OOM: silently skip snapshot (graceful degradation) */

  *snapshot = *state; /* shallow copy — all fields are value types */

  /* The snapshot's future must be NULL (it is the old state, not a redo
   * target) and its history chain stays as-is (previous snapshots). */
  snapshot->future = NULL;

  /* Clear the current redo chain: a new move invalidates all redo states */
  if (state->future)
    {
      free_future_chain (state->future);
      state->future = NULL;
    }

  /* Push: current state's history now points to the snapshot */
  state->history = snapshot;
}

bool
game_undo (game_t **state)
{
  if (!state || !*state)
    return false;

  game_t *cur = *state;

  /* Must have at least one history node to undo to */
  if (!cur->history)
    return false;

  /* Walk back through history, skipping AI-player states, until we reach
   * a state where current_player is human (or we run out of history). */
  do
    {
      game_t *prev = cur->history;

      /* Link: prev <-> cur becomes prev as current, cur goes to future */
      prev->future = cur;
      cur = prev;
    }
  while (cur->history && cur->player_list[cur->current_player].is_ai);

  *state = cur;
  return true;
}

bool
game_redo (game_t **state)
{
  if (!state || !*state)
    return false;

  game_t *cur = *state;

  /* Must have at least one future node to redo to */
  if (!cur->future)
    return false;

  /* Walk forward through future, skipping AI-player states */
  do
    {
      game_t *next = cur->future;

      /* Link: next->history should already point to cur from push_state,
       * but ensure the back-link is correct after undo shuffling. */
      next->history = cur;
      cur = next;
    }
  while (cur->future && cur->player_list[cur->current_player].is_ai);

  *state = cur;
  return true;
}
