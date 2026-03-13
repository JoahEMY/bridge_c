/**
 * @file format.c
 * @brief Implementation of formatting utilities for Bridge data types.
 */

#include "core/format.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

const char *
card_val_to_str (value_t v)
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

char
card_color_to_char (color_t c)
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

const char *
vuln_to_str (vulnerability_t v)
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

const char *
trump_to_str (color_t trump)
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

char
dir_to_char (direction_t d)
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

const char *
dir_to_str (direction_t d)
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

void
format_suit_to_str (char *buf, size_t size, suit_bitboard_t bb)
{
  if (!buf || size == 0)
    return;
  buf[0] = '\0';

  if (bb == 0)
    {
      strncpy (buf, "_ _ _", size);
      return;
    }

  bool first = true;
  size_t written = 0;
  for (int bit = 12; bit >= 0; bit--)
    {
      if (bb & (1u << bit))
        {
          const char *val_str = card_val_to_str ((value_t)(bit + 2));
          int n = snprintf (buf + written, size - written, "%s%s",
                            first ? "" : " ", val_str);
          if (n > 0)
            written += n;
          first = false;
        }
    }
}

void
format_write_hand_to_file (FILE *f, const hand_t *hand)
{
  /* Display suits in S, H, D, C order */
  static const color_t display_suits[4] = { SPADE, HEART, DIAMOND, CLUB };
  char buf[64];

  for (int si = 0; si < 4; si++)
    {
      color_t suit = display_suits[si];
      format_suit_to_str (buf, sizeof (buf), hand->suits[suit]);
      fprintf (f, "%c: %s\n", card_color_to_char (suit), buf);
    }
}

void
format_compass_hands (FILE *f, const hand_t hands[4])
{
  /* Formats 4 hands in a generic compass layout.
   * This is retained for alternative display modes or debugging outputs
   * separate from the main history diagram. */
  static const color_t display_suits[4] = { SPADE, HEART, DIAMOND, CLUB };
  char buf1[64], buf2[64];

  fprintf (f, "North\n");
  for (int i = 0; i < 4; i++)
    {
      color_t s = display_suits[i];
      format_suit_to_str (buf1, sizeof (buf1), hands[NORTH].suits[s]);
      fprintf (f, "          %c: %s\n", card_color_to_char (s), buf1);
    }

  fprintf (f, "West                East\n");
  for (int i = 0; i < 4; i++)
    {
      color_t s = display_suits[i];
      format_suit_to_str (buf1, sizeof (buf1), hands[WEST].suits[s]);
      format_suit_to_str (buf2, sizeof (buf2), hands[EAST].suits[s]);

      char left[128];
      snprintf (left, sizeof (left), "%c: %s", card_color_to_char (s), buf1);
      fprintf (f, "%-20s%c: %s\n", left, card_color_to_char (s), buf2);
    }

  fprintf (f, "          South\n");
  for (int i = 0; i < 4; i++)
    {
      color_t s = display_suits[i];
      format_suit_to_str (buf1, sizeof (buf1), hands[SOUTH].suits[s]);
      fprintf (f, "          %c: %s\n", card_color_to_char (s), buf1);
    }
}

void
format_integrated_diagram (FILE *f, const game_t *state, int deal_num)
{
  const hand_t *hands = state->initial_hands;
  char bN[4][64], bS[4][64], bW[4][64], bE[4][64];

  /* Pre-format all 16 suit strings (4 suits x 4 players) into temporary
   * buffers. This allows for precise fixed-width alignment when constructing
   * the 2D layout. */
  for (int i = 0; i < 4; i++)
    {
      format_suit_to_str (bN[i], 64, hands[NORTH].suits[i]);
      format_suit_to_str (bS[i], 64, hands[SOUTH].suits[i]);
      format_suit_to_str (bW[i], 64, hands[WEST].suits[i]);
      format_suit_to_str (bE[i], 64, hands[EAST].suits[i]);
    }

  char header_left[64];
  if (state->contract_level > 0)
    snprintf (header_left, sizeof (header_left), "%d. %d%s", deal_num,
              state->contract_level, trump_to_str (state->trump));
  else
    snprintf (header_left, sizeof (header_left), "%d. Pass", deal_num);

  char center_N_S[128];
  snprintf (center_N_S, sizeof (center_N_S), "S: %s", bN[0]);

  /* Top Section: Ensure the contract, North's Spades, and vulnerability are
   * cleanly aligned on the first row. */
  fprintf (f, "%-20s%-24s%s\n", header_left, center_N_S,
           vuln_to_str (state->vulnerability));

  /* North's remaining suits, vertically aligned under Spades. */
  fprintf (f, "                    H: %s\n", bN[1]);
  fprintf (f, "                    D: %s\n", bN[2]);
  fprintf (f, "                    C: %s\n", bN[3]);

  /* North directional label */
  fprintf (f, "                    North\n");

  /* Middle Section: Side-by-side display of West and East hands.
   * West is padded to heavily offset East to the right. */
  char buf_left[128];
  snprintf (buf_left, sizeof (buf_left), "S: %s", bW[0]);
  fprintf (f, "%-44sS: %s\n", buf_left, bE[0]);

  snprintf (buf_left, sizeof (buf_left), "H: %s", bW[1]);
  fprintf (f, "%-44sH: %s\n", buf_left, bE[1]);

  /* The Diamond row ingeniously embeds the West and East player labels between
   * the suits. */
  char D_west_label[128];
  snprintf (D_west_label, sizeof (D_west_label), "D: %s West", bW[2]);
  fprintf (f, "%-35sEast     D: %s\n", D_west_label, bE[2]);

  snprintf (buf_left, sizeof (buf_left), "C: %s", bW[3]);
  fprintf (f, "%-44sC: %s\n", buf_left, bE[3]);

  /* Bottom Section: South's hand, centered directly beneath North. */
  fprintf (f, "                    South\n");
  fprintf (f, "                    S: %s\n", bS[0]);
  fprintf (f, "                    H: %s\n", bS[1]);
  fprintf (f, "                    D: %s\n", bS[2]);
  fprintf (f, "                    C: %s\n", bS[3]);
}
