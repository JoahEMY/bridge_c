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
format_write_hand_to_file (FILE *f, const hand_t *hand)
{
  /* Display suits in S, H, D, C order */
  static const color_t display_suits[4] = { SPADE, HEART, DIAMOND, CLUB };

  for (int si = 0; si < 4; si++)
    {
      color_t suit = display_suits[si];
      suit_bitboard_t bb = hand->suits[suit];

      fprintf (f, "  %c:", card_color_to_char (suit));

      if (bb == 0)
        {
          fprintf (f, " ___");
        }
      else
        {
          /* Iterate values descending: Ace=bit12 ... Two=bit0 */
          bool first = true;
          for (int bit = 12; bit >= 0; bit--)
            {
              if (bb & (1u << bit))
                {
                  value_t v = (value_t)(bit + 2);
                  fprintf (f, " %s", card_val_to_str (v));
                  first = false;
                }
            }
          if (first)
            fprintf (f, " ___");
        }
      fprintf (f, "\n");
    }
}
