#define _POSIX_C_SOURCE 200809L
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
#include "utils/utils.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Utilities
 * ============================================================================
 */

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

/* ============================================================================
 * Initialization
 * ============================================================================
 */

/**
 * @brief Initializes a new Bridge game
 *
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
  memset (state, 0, sizeof (game_t));

  /* 1. Initialize all 4 players and their initial hands snapshot */
  for (int i = 0; i < 4; i++)
    {
      hand_init (&state->player_list[i].hand);
      hand_init (&state->initial_hands[i]);
      state->player_list[i].placement = (direction_t)i;
      state->player_list[i].is_ai = false;
      state->player_list[i].tricks_won = 0;
    }

  /* 2. Game state defaults */
  state->current_player = NORTH;
  state->dealer = NORTH;
  state->dummy = UNKNOWN_DIRECTION;
  state->trump = 0;
  state->vulnerability = VULN_NONE;
  state->phase = PHASE_BIDDING;
  state->contract_level = 0;

  /* 3. Empty current trick (mark cards as invalid) */
  for (int i = 0; i < 4; i++)
    state->current_trick.cards[i].id = -1;
  state->current_trick.leader = NORTH; /* overwritten on first card */
  state->current_trick.winner = NORTH; /* overwritten when trick completes */

  /* 4. No completed tricks yet (F25) */
  state->played_trick_count = 0;

  /* 5. Cumulative Chicago scores (zeroed only on true first game) */
  state->ns_score = 0;
  state->ew_score = 0;

  /* 6. Empty auction (F37) */
  state->bid_count = 0;

  /* 7. Default settings */
  state->settings.debug = false;
  state->settings.random_seed = 0;
  state->settings.ai_time = 5;
  state->settings.ai_mode = AI_EXPECTIMINIMAX;
  state->settings.shuffle_algo[0] = '\0';
  state->settings.ai_expecti_depth = 4;
  state->settings.ai_pimc_samples = 100;
  state->settings.ai_expecti_scoring[0] = '\0';
}

/**
 * @brief Create a new game on the heap
 * @return Pointer to allocated game, or NULL on failure
 */
game_t *
game_new (void)
{
  game_t *state = (game_t *)malloc (sizeof (game_t));
  if (state)
    {
      memset (state, 0, sizeof (game_t));
    }
  if (!state)
    return NULL;

  game_init (state);
  return state;
}

void
free_undo (game_t *state)
{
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
}

void
free_redo (game_t *state)
{
  game_t *f = state->future;
  while (f)
    {
      game_t *next = f->future;
      f->history = NULL;
      f->future = NULL;
      free (f);
      f = next;
    }
}

/**
 * @brief Free a heap-allocated game
 *
 * @note Frees history chain recursively when F13 implemented
 */
void
game_clear_history (game_t *state)
{
  if (!state)
    return;

  /* Free the undo (history) chain */
  /* Free the undo (history) chain */
  free_undo (state);

  /* Free the redo (future) chain */
  free_redo (state);
}

/**
 * @brief Free a heap-allocated game
 *
 * @note Frees history chain recursively via game_clear_history
 */
void
game_free (game_t *state)
{
  if (!state)
    return;

  game_clear_history (state);
  free (state);
}

/* ============================================================================
 * Distribution (Fisher-Yates)
 * ============================================================================
 */

/**
 * @brief Distributes 52 cards to 4 players using Fisher-Yates shuffle
 *
 *
 * Creates a full deck, shuffles it using the Fisher-Yates algorithm (F7),
 * and distributes 13 cards to each player in rotation.
 * Players must already be initialized via game_init().
 */
void
game_deal (game_t *state)
{
  /* Create full deck (52 cards: 4 suits × 13 values) */
  card_t deck[52];
  int idx = 0;

  for (int c = CLUB; c <= SPADE; c++)
    {
      for (int v = TWO; v <= ACE; v++)
        {
          deck[idx++] = card_create ((color_t)c, (value_t)v);
        }
    }

  /* Shuffle deck using Fisher-Yates (F7) */
  if (state->settings.random_seed == 0)
    {
      state->settings.random_seed = random_init (0);
    }

  if (state->settings.shuffle_algo[0] != '\0'
      && strcmp (state->settings.shuffle_algo, "naive") == 0)
    {
      naive_shuffle (deck, state->settings.random_seed);
    }
  else
    {
      /* Default is fisher-yates */
      fisher_yates_shuffle (deck, state->settings.random_seed);
    }

  /* Distribute cards to players (13 each, rotating) */
  for (int i = 0; i < 52; i++)
    {
      direction_t player = (direction_t)(i % 4);
      player_add_card (&state->player_list[player], deck[i]);
    }

  /* Snapshot initial hands for F25 */
  for (int i = 0; i < 4; i++)
    {
      state->initial_hands[i] = state->player_list[i].hand;
    }
}

/* ============================================================================
 * Move Validation
 * ============================================================================
 */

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
  /* 0. Must be in play phase */
  if (state->phase != PHASE_PLAY)
    {
      fprintf (stderr, "[ERROR] : not playing phase\n");
      return false;
    }
  // 1. Must be player's turn
  if (player != state->current_player)
    {
      fprintf (stderr, "[ERROR] : not your playing turn\n");
      return false;
    }

  /* 2. Must have the card */
  if (!player_has_card (&state->player_list[player], card))
    {
      fprintf (stderr, "[ERROR] : %s do not have %s of %s\n",
               direction_to_string (
                   get_relative_position (player, state->me_absolute)),
               value_to_string (card.value), color_to_string (card.color));
      return false;
    }

  /* 3. Follow suit rule
   * Find lead card (first card played in trick) */
  card_t lead_card;
  lead_card.id = -1; /* Invalid marker */

  for (int i = 0; i < 4; i++)
    {
      if (state->current_trick.cards[i].id != -1)
        {
          lead_card = state->current_trick.cards[i];
          break;
        }
    }

  /* If first card of trick, always legal */
  if (lead_card.id == -1)
    return true;

  /* Must follow suit if possible */
  if (card.color != lead_card.color)
    return !player_has_color (&state->player_list[player], lead_card.color);

  return true;
}

/* ============================================================================
 * Play a Card
 * ============================================================================
 */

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
  /* 1. Validate move */
  printf ("%s 1\n", __func__);
  if (!game_is_legal_move (state, player, card))
    {
      fprintf (
          stderr,
          "[ERROR] : card move invalid (must follow suit or legal play)\n");
      return false;
    }
  printf ("%s 2\n", __func__);
  /* 1b. Snapshot state before mutation (F13) */
  game_push_state (state);
  printf ("%s 3\n", __func__);
  /* 2. Remove card from hand */
  player_remove_card (&state->player_list[player], card);
  printf ("%s 4\n", __func__);
  /* 3. Count cards already in the trick (one loop does two jobs) */
  int cards_in_trick = 0;
  for (int i = 0; i < 4; i++)
    if (state->current_trick.cards[i].id != -1)
      cards_in_trick++;

  /* 4. First card of trick → record leader directly on current_trick (F25) */
  if (cards_in_trick == 0)
    state->current_trick.leader = player;
  printf ("%s 5\n", __func__);
  /* 5. Add card to trick */
  state->current_trick.cards[player] = card;
  printf ("%s 6\n", __func__);
  /* 6. Trick complete when 4th card is played */
  if (cards_in_trick == 3)
    {
      direction_t winner = game_trick_winner (state);
      state->player_list[winner].tricks_won++;

      /* Copy whole struct then set winner (F25) — no manual card loop */
      if (state->played_trick_count < 13)
        {
          state->played_tricks[state->played_trick_count]
              = state->current_trick;
          state->played_tricks[state->played_trick_count].winner = winner;
          state->played_trick_count++;
        }

      /* Clear trick for next one */
      for (int i = 0; i < 4; i++)
        state->current_trick.cards[i].id = -1;

      state->current_player = winner;

      if (state->played_trick_count == 13)
        set_game_phase (state, PHASE_FINISHED);
    }
  else
    {
      printf ("%s 7\n", __func__);
      state->current_player = get_next_player (player);
      printf ("%s 8\n", __func__);
    }

  return true;
}

/* ============================================================================
 * Determine Trick Winner
 * ============================================================================
 */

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
  /* Leader already recorded in current_trick — no scan needed */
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

/* ============================================================================
 * Game State
 * ============================================================================
 */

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
 * @brief Determine the doubled state from the bid history.
 * @return 0 = undoubled, 1 = doubled, 2 = redoubled
 */
static int
get_doubled_state (const game_t *state)
{
  for (int i = state->bid_count - 1; i >= 0; i--)
    {
      if (state->bids[i].type == BID_CALL)
        return 0;
      if (state->bids[i].type == BID_DOUBLE)
        return 1;
      if (state->bids[i].type == BID_REDOUBLE)
        return 2;
    }
  return 0;
}

/**
 * @brief Check if declarer's side is vulnerable.
 */
static bool
is_declarer_vulnerable (const game_t *state)
{
  direction_t d = state->declarer;
  if (state->vulnerability == VULN_ALL)
    return true;
  if (state->vulnerability == VULN_NONE)
    return false;
  if (state->vulnerability == VULN_NS)
    return (d == NORTH || d == SOUTH);
  /* VULN_EW */
  return (d == EAST || d == WEST);
}

/**
 * @brief Compute the per-trick value for contract tricks (below the line).
 *
 * Clubs/Diamonds (minor): 20 per trick
 * Hearts/Spades (major):  30 per trick
 * No Trump:               40 for the first trick, 30 for each subsequent
 */
static int
trick_value (color_t strain, int trick_index)
{
  if (strain == CLUB || strain == DIAMOND)
    return 20;
  if (strain == HEART || strain == SPADE)
    return 30;
  /* NO_TRUMP */
  return (trick_index == 0) ? 40 : 30;
}

/**
 * @brief Calculate the full Bridge score for the current deal.
 *
 * Standard duplicate Bridge scoring (Chicago / IMP style).
 */
score_result_t
game_calculate_score (const game_t *state)
{
  score_result_t r = { 0 };

  if (state->contract_level == 0)
    return r; /* Passed out: score is 0 */

  int doubled = get_doubled_state (state);
  bool vul = is_declarer_vulnerable (state);

  /* Tricks won by declarer's side */
  direction_t partner = get_partner (state->declarer);
  r.tricks_made = state->player_list[state->declarer].tricks_won
                  + state->player_list[partner].tricks_won;
  r.tricks_needed = 6 + state->contract_level;
  r.overtricks = r.tricks_made - r.tricks_needed;

  /* ================================================================
   * CONTRACT MADE (overtricks >= 0)
   * ================================================================ */
  if (r.overtricks >= 0)
    {
      /* --- Below the line (contract trick points) --- */
      for (int i = 0; i < state->contract_level; i++)
        r.below_the_line += trick_value (state->trump, i);

      if (doubled == 1)
        r.below_the_line *= 2;
      else if (doubled == 2)
        r.below_the_line *= 4;

      /* --- Overtrick bonus --- */
      if (doubled == 0)
        {
          /* Undoubled: same value as contract tricks */
          for (int i = 0; i < r.overtricks; i++)
            r.overtrick_bonus
                += trick_value (state->trump, state->contract_level + i);
        }
      else if (doubled == 1)
        {
          r.overtrick_bonus = r.overtricks * (vul ? 200 : 100);
        }
      else /* redoubled */
        {
          r.overtrick_bonus = r.overtricks * (vul ? 400 : 200);
        }

      /* --- Insult bonus (making doubled/redoubled) --- */
      if (doubled > 0)
        r.insult_bonus = 50;

      /* --- Game bonus --- */
      if (r.below_the_line >= 100)
        r.game_bonus = vul ? 500 : 300;
      else
        r.partscore_bonus = 50;

      /* --- Slam bonus --- */
      if (state->contract_level == 6)
        r.slam_bonus = vul ? 750 : 500; /* small slam */
      else if (state->contract_level == 7)
        r.slam_bonus = vul ? 1500 : 1000; /* grand slam */

      /* --- Total --- */
      r.declarer_total = r.below_the_line + r.overtrick_bonus + r.insult_bonus
                         + r.game_bonus + r.partscore_bonus + r.slam_bonus;
    }
  /* ================================================================
   * CONTRACT DEFEATED (overtricks < 0 → undertricks)
   * ================================================================ */
  else
    {
      int undertricks = -r.overtricks;
      int pen = 0;

      if (doubled == 0)
        {
          /* Undoubled: 50 (not-vul) or 100 (vul) per undertrick */
          pen = undertricks * (vul ? 100 : 50);
        }
      else if (doubled == 1)
        {
          /* Doubled undertrick schedule */
          if (vul)
            {
              /* Vul doubled: 200 + 300 each subsequent */
              pen = 200; /* 1st */
              if (undertricks > 1)
                pen += (undertricks - 1) * 300;
            }
          else
            {
              /* Not-vul doubled: 100, 200, 200, 300 each subsequent */
              pen = 100; /* 1st */
              if (undertricks > 1)
                pen += 200; /* 2nd */
              if (undertricks > 2)
                pen += 200; /* 3rd */
              if (undertricks > 3)
                pen += (undertricks - 3) * 300; /* 4th+ */
            }
        }
      else /* redoubled */
        {
          /* Redoubled: double the doubled penalties */
          if (vul)
            {
              pen = 400;
              if (undertricks > 1)
                pen += (undertricks - 1) * 600;
            }
          else
            {
              pen = 200;
              if (undertricks > 1)
                pen += 400;
              if (undertricks > 2)
                pen += 400;
              if (undertricks > 3)
                pen += (undertricks - 3) * 600;
            }
        }

      r.undertrick_pen = pen;
      r.declarer_total = -pen;
    }

  return r;
}

int
game_get_declarer_score (const game_t *state)
{
  return game_calculate_score (state).declarer_total;
}

/* ============================================================================
 * Setters
 * ============================================================================
 */

/**
 * @brief Set the trump suit for the current contract
 *
 *
 */
void
game_set_trump (game_t *state, color_t trump)
{
  state->trump = trump;
}

void
set_game_phase (game_t *g, game_phase_t new_phase)
{
  if (g->phase == new_phase)
    return;

  game_phase_t old = g->phase;
  g->phase = new_phase;

  if (g->on_phase_change)
    {
      g->on_phase_change (old, new_phase, g->phase_change_data);
    }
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

/* ============================================================================
 * Bidding Orchestration (F37)
 * ============================================================================
 */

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
      fprintf (stderr, "[ERROR] : not bidding phase\n");
      return false;
    }

  if (state->bid_count >= BRIDGE_MAX_BIDS)
    {
      fprintf (stderr, "[ERROR] : max bid exceded\n");
      return false;
    }

  if (bid.bidder != state->current_player)
    {
      fprintf (stderr, "[ERROR] : not %s bidding turn, it is %s turn\n",
               direction_to_string (bid.bidder),
               direction_to_string (state->current_player));
      return false;
    }
  if (!bidding_is_valid (state->bids, state->bid_count, bid))
    {
      fprintf (stderr, "[ERROR] : bid invalid\n");
      return false;
    }

  /* Snapshot state before mutation (F13) */
  game_push_state (state);

  state->bids[state->bid_count++] = bid;
  state->current_player = get_next_player (state->current_player);

  if (bidding_is_over (state->bids, state->bid_count))
    {
      contract_t c = bidding_get_contract (state->bids, state->bid_count);

      if (c.passed_out)
        {
          /* 4 passes: no contract. Use dealer as sentinel for history (F25).
           */
          state->declarer = state->dealer;
          set_game_phase (state, PHASE_FINISHED);
        }
      else
        {
          state->trump = c.strain;
          state->contract_level = c.level;
          state->declarer = c.declarer;
          state->dummy = get_partner (c.declarer);
          /* First lead = player left of declarer (clockwise) */
          state->current_player = get_next_player (c.declarer);
          set_game_phase (state, PHASE_PLAY);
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

/* ============================================================================
 * Undo / Redo (F13)
 * ============================================================================
 */

/**
 * @brief Free the entire future (redo) chain from a given node.
 */
static void
free_future_chain (game_t *node)
{
  while (node)
    {
      game_t *next = node->future;
      free (node);
      node = next;
    }
}

void
game_push_state (game_t *state)
{
  if (!state)
    return;

  /* 1. New move: clear the entire future branch (Redo is no longer valid) */
  if (state->future)
    {
      if (state->settings.debug)
        fprintf (stderr,
                 "[UNDO-TRACE] game_push_state: DESTROYING redo chain! "
                 "current_player=%s phase=%d bid_count=%d\n",
                 direction_to_string (state->current_player), state->phase,
                 state->bid_count);
      free_future_chain (state->future);
      state->future = NULL;
    }

  /* 2. Allocate the snapshot */
  game_t *snapshot = malloc (sizeof (game_t));
  if (!snapshot)
    return;

  /* 3. The snapshot takes the current data (including state->history) */
  memcpy (snapshot, state, sizeof (game_t));
  snapshot->future = NULL; /* It's a memory (snapshot), it has no future */

  /* 4. The current state points to the snapshot as its history (past) */
  state->history = snapshot;
}

static void
undo_one_step (game_t *state)
{
  game_t *past = state->history;

  /* 1. Save the current state in the future stack */
  game_t *redo_node = malloc (sizeof (game_t));
  memcpy (redo_node, state, sizeof (game_t));
  redo_node->future = state->future; /* Link it to the existing future */
  redo_node->history = NULL;         /* No history for a future node */

  /* 2. Overwrite the current state with the previous state */
  memcpy (state, past, sizeof (game_t));
  state->future = redo_node; /* Our future is now the state we just left */

  /* 3. Free the past node (since it's now in 'state') */
  free (past);
}

static void
redo_one_step (game_t *state)
{
  game_t *fut = state->future;

  /* 1. Save the current state in the past stack */
  game_t *undo_node = malloc (sizeof (game_t));
  memcpy (undo_node, state, sizeof (game_t));
  undo_node->history = state->history; /* Link it to the existing history */
  undo_node->future = NULL;            /* No future for a past node */

  /* 2. Overwrite current state with the future state */
  memcpy (state, fut, sizeof (game_t));
  state->history = undo_node; /* Our history is now the state we just left */

  /* 3. Free the future node (since it's now in 'state') */
  free (fut);
}

bool
game_undo (game_t *state)
{
  if (!state || !state->history)
    return false;

  if (state->settings.debug)
    fprintf (stderr,
             "[UNDO-TRACE] game_undo: starting from current_player=%s "
             "is_ai=%d history=%s future=%s\n",
             direction_to_string (state->current_player),
             state->player_list[state->current_player].is_ai,
             state->history ? "yes" : "NULL", state->future ? "yes" : "NULL");

  /* Step back one move, and continue as long as it's an AI turn */
  do
    {
      undo_one_step (state);
      if (state->settings.debug)
        fprintf (stderr,
                 "[UNDO-TRACE]   stepped back -> current_player=%s is_ai=%d "
                 "history=%s future=%s\n",
                 direction_to_string (state->current_player),
                 state->player_list[state->current_player].is_ai,
                 state->history ? "yes" : "NULL",
                 state->future ? "yes" : "NULL");
    }
  while (state->history && state->player_list[state->current_player].is_ai);

  if (state->settings.debug)
    fprintf (stderr,
             "[UNDO-TRACE] game_undo: STOPPED at current_player=%s is_ai=%d "
             "history=%s future=%s  <- loop exit because history=%s OR "
             "is_ai=%d\n",
             direction_to_string (state->current_player),
             state->player_list[state->current_player].is_ai,
             state->history ? "yes" : "NULL", state->future ? "yes" : "NULL",
             state->history ? "yes(still has past)" : "NULL(end of chain)",
             state->player_list[state->current_player].is_ai);
  return true;
}

bool
game_redo (game_t *state)
{
  if (!state || !state->future)
    return false;

  /* Step forward one move, and continue as long as it's an AI turn */
  do
    {
      redo_one_step (state);
    }
  while (state->future && state->player_list[state->current_player].is_ai);

  return true;
}
