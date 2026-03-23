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
#include "core/game.h"
#include <stdbool.h>
#include <stdio.h>

/* =========================================================================
 * Local helpers
 * ========================================================================= */

/** Value → short string: "A","K","Q","J","10","9",...,"2" */
static const char *
val_str (value_t v)
{
  switch (v)
    {
    case ACE:
      return "A";
    case KING:
      return "K";
    case QUEEN:
      return "Q";
    case JACK:
      return "J";
    case TEN:
      return "10";
    case NINE:
      return "9";
    case EIGHT:
      return "8";
    case SEVEN:
      return "7";
    case SIX:
      return "6";
    case FIVE:
      return "5";
    case FOUR:
      return "4";
    case THREE:
      return "3";
    case TWO:
      return "2";
    default:
      return "?";
    }
}

/** Color → single char: 'S','H','D','C' */
static char
color_char (color_t c)
{
  switch (c)
    {
    case SPADE:
      return 'S';
    case HEART:
      return 'H';
    case DIAMOND:
      return 'D';
    case CLUB:
      return 'C';
    default:
      return '?';
    }
}

/** Vulnerability → "None Vuln" / "NS Vuln" / "EW Vuln" / "All Vuln" */
static const char *
vuln_str (vulnerability_t v)
{
  switch (v)
    {
    case VULN_NS:
      return "NS Vuln";
    case VULN_EW:
      return "EW Vuln";
    case VULN_ALL:
      return "All Vuln";
    default:
      return "None Vuln";
    }
}

/** Trump color → "NT","S","H","D","C" */
static const char *
trump_str (color_t trump)
{
  switch (trump)
    {
    case SPADE:
      return "S";
    case HEART:
      return "H";
    case DIAMOND:
      return "D";
    case CLUB:
      return "C";
    default:
      return "NT";
    }
}

/** Direction → first letter: 'N','E','S','W' */
static char
dir_char (direction_t d)
{
  switch (d)
    {
    case NORTH:
      return 'N';
    case EAST:
      return 'E';
    case SOUTH:
      return 'S';
    case WEST:
      return 'W';
    default:
      return '?';
    }
}

/** Direction → full name */
static const char *
dir_name (direction_t d)
{
  switch (d)
    {
    case NORTH:
      return "North";
    case EAST:
      return "East";
    case SOUTH:
      return "South";
    case WEST:
      return "West";
    default:
      return "?";
    }
}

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
  snprintf (buf, 5, "%s%c", val_str (card.value), color_char (card.color));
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
           trump_str (state->trump), dir_char (state->dealer),
           vuln_str (state->vulnerability));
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
  fprintf (f, "Vulnerability: %s\n", vuln_str (state->vulnerability));
  fprintf (f, "Dealer: %s\n", dir_name (state->dealer));
  fprintf (f, "# Initial Hands (Snapshot)\n");

  /* Directions in standard order */
  static const direction_t dirs[4] = { NORTH, EAST, SOUTH, WEST };
  /* Display suits in S, H, D, C order */
  static const color_t display_suits[4] = { SPADE, HEART, DIAMOND, CLUB };

  for (int di = 0; di < 4; di++)
    {
      direction_t d = dirs[di];
      const hand_t *hand = game_get_hand (state, d);

      fprintf (f, "%s\n", dir_name (d));

      for (int si = 0; si < 4; si++)
        {
          color_t suit = display_suits[si];
          suit_bitboard_t bb = hand->suits[suit];

          fprintf (f, " %c:", color_char (suit));

          if (bb == 0)
            {
              fprintf (f, " ___");
            }
          else
            {
              /* Iterate values descending: Ace=bit12 ... Two=bit0 */
              for (int bit = 12; bit >= 0; bit--)
                {
                  if (bb & (1u << bit))
                    {
                      value_t v = (value_t)(bit + 2); /* bit 0 = TWO=2 */
                      fprintf (f, " %s", val_str (v));
                    }
                }
            }
          fprintf (f, "\n");
        }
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

      fprintf (f, "%s: ", dir_name (b->bidder));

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
          fprintf (f, "%d%s", b->level, trump_str (b->strain));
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
  fprintf (f, "Lead: %c:%s\n", dir_char (lead),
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
          fprintf (f, " %c:%s", dir_char (d),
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
  int ns = game_get_tricks_won (state, NORTH)
           + game_get_tricks_won (state, SOUTH);
  int ew
      = game_get_tricks_won (state, EAST) + game_get_tricks_won (state, WEST);

  fprintf (f, "Final score: North/South=%d East/West=%d\n", ns, ew);
}
