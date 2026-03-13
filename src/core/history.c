/**
 * @file history.c
 * @brief Write the [history] section of a Bridge save file (F25).
 *
 * Format that needs to be produced:
 *
 *   [history]
 *   0. 4H               S: A K Q J              None Vuln
 *                       H: 10 9 8
 *                       D: _ _ _
 *                       C: 7 6 5
 *                       North
 *   S: 9 7 6                                    S: 8 5 4
 *   H: Q 7 5                                    H: A K J
 *   D: A K J West                      East     D: Q 3 2
 *   C: K Q J                                    C: A
 *                       South
 *                       S: 2 3 4
 *                       H: 2 3 4
 *                       D: 2 3 4
 *                       C: 2 3 4
 *   Lead: H 4
 *
 *   North: 1H; East: P; South: 2H; West: P;
 *
 *   Trick 1: E:10S S:9S W:2S N:JS
 *   Trick 2: N:KH E:2H S:5H W:4H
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
  format_integrated_diagram (f, state, deal_num);

  /* Lead = first card of trick 0, printed before bidding */
  if (state->played_trick_count > 0)
    {
      const played_trick_t *first = &state->played_tricks[0];
      card_t lead_card = first->cards[first->leader];
      fprintf (f, "Lead: %c %s\n", card_color_to_char (lead_card.color),
               card_val_to_str (lead_card.value));
    }

  write_bidding (f, state);
  write_play (f, state);

  if (state->phase == PHASE_FINISHED)
    write_final_score (f, state);
}

/**
 * Write the bidding sequence:
 *   North: 1H; East: P; South: 2H; West: P;
 *
 * If no bids, nothing is written.
 */
static void
write_bidding (FILE *f, const game_t *state)
{
  if (state->bid_count == 0)
    return;

  fprintf (f, "\n");

  for (int i = 0; i < state->bid_count; i++)
    {
      const bid_t *b = &state->bids[i];

      fprintf (f, "%s: ", dir_to_str (b->bidder));

      switch (b->type)
        {
        case BID_PASS:
          fprintf (f, "P");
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
 *   Trick 1: E:10S S:9S W:2S N:JS
 *   Trick 2: N:KH E:2H S:5H W:4H
 *
 * Note: the Lead is written in history_write before the bidding.
 * If no tricks played, nothing is written.
 * Each trick line lists all 4 cards in the order: leader, then clockwise.
 */
static void
write_play (FILE *f, const game_t *state)
{
  if (state->played_trick_count == 0)
    return;

  fprintf (f, "\n");
  char buf[5];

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
