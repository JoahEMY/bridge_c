#include "ui/utils/utils.h"

char *
direction_to_string (direction_t direction)
{
  switch (direction)
    {
    case NORTH:
      return "NORTH";
      break;

    case EAST:
      return "EAST";
      break;

    case SOUTH:
      return "SOUTH";
      break;

    case WEST:
      return "WEST";
      break;

    default:
      return "NAN";
      break;
    }
}

char *
color_to_string (color_t color)
{
  switch (color)
    {
    case CLUB:
      return "CLUB";
      break;

    case DIAMOND:
      return "DIAMOND";
      break;

    case HEART:
      return "HEART";
      break;

    case SPADE:
      return "SPADE";
      break;

    default:
      return "NAN";
      break;
    }
}

char *
value_to_string (value_t value)
{
  if (value < JACK)
    {
      static char str[12];
      snprintf (str, sizeof (str), "%d", value);
      return str;
    }
  else if (value == JACK)
    {
      return "J";
    }
  else if (value == QUEEN)
    {
      return "Q";
    }
  else if (value == KING)
    {
      return "K";
    }
  else if (value == ACE)
    {
      return "A";
    }
  else
    {
      return "NAN";
    }
}

char *
hand_to_string (hand_t hand)
{
  static char hand_str[64];
  hand_str[0] = '\0';
  for (color_t color = CLUB; color <= SPADE; color++)
    {
      for (value_t value = TWO; value <= ACE; value++)
        {
          if (hand.suits[color] & card_to_bit (value))
            {
              strcat (hand_str, color_to_string (color));
              strcat (hand_str, "-");
              strcat (hand_str, value_to_string (value));
              strcat (hand_str, " ");
            }
        }
    }
  return hand_str;
}