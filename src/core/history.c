/**
 * @file history.c
 * @brief Write the [history] section of a Bridge save file (F25).
 *
 * Format that needs to be produced:
 *
 *   [history]
 *   0. 4H N: 0 0 NS Vuln
 *   Vulnerability: NS Vuln
 *   Dealer: North
 *   # Initial Hands (Snapshot)
 *   North
 *    S: A K Q J
 *    H: 10 9 8
 *    D: ___
 *    C: 7 6 5
 *   East
 *    ...
 *   South
 *    ...
 *   West
 *    ...
 *
 *   # Bidding sequence
 *   North: 1H; East: Pass; South: 2H; West: Pass;
 *
 *   # Play
 *   Lead: N:KS
 *   Trick 1: N:KS E:2S S:3S W:4S
 *
 *   Final score: North/South=10 East/West=3
 */

#include "core/history.h"
#include "core/card.h"
#include "core/format.h"
#include "core/game.h"
#include <stdbool.h>
#include <stdio.h>

/* =========================================================================
 * Local helpers
 * ========================================================================= */

/** Build a compact card string "ValueSuit" (e.g. "AS", "10H"). */
static char *
card_compact (card_t card, char buf[5])
{
  if (card.id < 0)
    {
      buf[0] = '?';
      buf[1] = '\0';
      return buf;
    }
  snprintf (buf, 5, "%s%c", card_val_to_str (card.value),
            card_color_to_char (card.color));
  return buf;
}

/* =========================================================================
 * Forward declarations
 * ========================================================================= */

static void write_header (FILE *f, const game_t *state, int deal_num);
static void write_initial_hands (FILE *f, const game_t *state);
static void write_bidding (FILE *f, const game_t *state);
static void write_play (FILE *f, const game_t *state);
static void write_final_score (FILE *f, const game_t *state);

/**
 * @brief Write the full [history] section to an open file (F25).
 *
 * Sections in order:
 *   1. Contract / vulnerability header
 *   2. Initial hand snapshot (for Replay)
 *   3. Bidding sequence
 *   4. Play (lead + tricks)
 *   5. Final score (if game finished)
 */
void
history_write (FILE *f, const game_t *state, int deal_num)
{
  fprintf (f, "[history]\n");
  write_header (f, state, deal_num);
  write_initial_hands (f, state);
  write_bidding (f, state);
  write_play (f, state);
  if (state->phase == PHASE_FINISHED)
    write_final_score (f, state);
}

/* =========================================================================
 * Implementations
 * ========================================================================= */

/**
 * Write the contract header line:
 *   0. 4H N: 0 0 NS Vuln
 * Format: [deal_num]. [level][trump] [dealer_char]: 0 0 [vuln]
 */
static void
write_header (FILE *f, const game_t *state, int deal_num)
{
  fprintf (f, "%d. %d%s %c: 0 0 %s\n", deal_num, state->contract_level,
           trump_to_str (state->trump), dir_to_char (state->dealer),
           vuln_to_str (state->vulnerability));
}

/**
 * Write:
 *   Vulnerability: NS Vuln
 *   Dealer: North
 *   # Initial Hands (Snapshot)
 *   North
 *    S: A K Q J
 *    H: 10 9 8
 *    D: ___
 *    C: 7 6 5
 *   East
 *    ...
 *   South
 *    ...
 *   West
 *    ...
 *
 * Values descending (Ace down to Two), space-separated.
 * Empty suit → "___".
 * Suit order: S, H, D, C (displayed).
 */
static void
write_initial_hands (FILE *f, const game_t *state)
{
  fprintf (f, "Vulnerability: %s\n", vuln_to_str (state->vulnerability));
  fprintf (f, "Dealer: %s\n", dir_to_str (state->dealer));
  fprintf (f, "# Initial Hands (Snapshot)\n");

  /* Directions in standard order */
  static const direction_t dirs[4] = { NORTH, EAST, SOUTH, WEST };

  for (int di = 0; di < 4; di++)
    {
      direction_t d = dirs[di];
      fprintf (f, "%s\n", dir_to_str (d));
      format_write_hand_to_file (f, &state->initial_hands[d]);
    }
}

/**
 * Write the bidding sequence:
 *   # Bidding sequence
 *   North: 1H; East: Pass; South: 2H; West: Pass;
 *
 * If no bids, nothing is written.
 */
static void
write_bidding (FILE *f, const game_t *state)
{
  if (state->bid_count == 0)
    return;

  fprintf (f, "# Bidding sequence\n");

  for (int i = 0; i < state->bid_count; i++)
    {
      const bid_t *b = &state->bids[i];

      fprintf (f, "%s: ", dir_to_str (b->bidder));

      switch (b->type)
        {
        case BID_PASS:
          fprintf (f, "Pass");
          break;
        case BID_DOUBLE:
          fprintf (f, "X");
          break;
        case BID_REDOUBLE:
          fprintf (f, "XX");
          break;
        case BID_CALL:
          fprintf (f, "%d%s", b->level, trump_to_str (b->strain));
          break;
        }

      fprintf (f, ";");

      /* Newline after every complete round (4 bids) */
      if ((i + 1) % 4 == 0)
        fprintf (f, "\n");
      else
        fprintf (f, " ");
    }

  /* Final newline if last round was incomplete */
  if (state->bid_count % 4 != 0)
    fprintf (f, "\n");
}

/**
 * Write the play section:
 *   # Play
 *   Lead: N:KS
 *   Trick 1: N:KS E:2S S:3S W:4S
 *   Trick 2: ...
 *
 * If no tricks played, nothing is written.
 * Each trick line lists all 4 cards in the order: leader, then clockwise.
 */
static void
write_play (FILE *f, const game_t *state)
{
  if (state->played_trick_count == 0)
    return;

  fprintf (f, "# Play\n");

  /* Lead = first card of trick 0 */
  const played_trick_t *first = &state->played_tricks[0];
  direction_t lead = first->leader;
  char buf[5];
  fprintf (f, "Lead: %c:%s\n", dir_to_char (lead),
           card_compact (first->cards[lead], buf));

  for (int t = 0; t < state->played_trick_count; t++)
    {
      const played_trick_t *pt = &state->played_tricks[t];
      direction_t leader = pt->leader;

      fprintf (f, "Trick %d:", t + 1);

      /* Emit cards starting from leader, clockwise */
      for (int i = 0; i < 4; i++)
        {
          direction_t d = (direction_t)((leader + i) % 4);
          fprintf (f, " %c:%s", dir_to_char (d),
                   card_compact (pt->cards[d], buf));
        }

      fprintf (f, "\n");
    }
}

/**
 * Write:
 *   Final score: North/South=10 East/West=3
 */
static void
write_final_score (FILE *f, const game_t *state)
{
  int ns
      = game_get_tricks_won (state, NORTH) + game_get_tricks_won (state, SOUTH);
  int ew
      = game_get_tricks_won (state, EAST) + game_get_tricks_won (state, WEST);

  fprintf (f, "Final score: North/South=%d East/West=%d\n", ns, ew);
}
