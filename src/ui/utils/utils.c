#include "ui/utils/utils.h"
#include "ui/cli/command.h"

const char *S_CLUB = "C";
const char *S_DIAMOND = "D";
const char *S_HEART = "H";
const char *S_SPADE = "S";
const char *S_NO_TRUMP = "NT";

int
support_utf8 (void)
{
  const char *lang = getenv ("LANG");
  const char *lc_all = getenv ("LC_ALL");
  const char *lc_ctype = getenv ("LC_CTYPE");

  if ((lang && strstr (lang, "UTF-8")) || (lc_all && strstr (lc_all, "UTF-8"))
      || (lc_ctype && strstr (lc_ctype, "UTF-8")))
    {
      return 1;
    }
  return 0;
}

char *
direction_to_string (direction_t direction)
{
  switch (direction)
    {
    case NORTH:
      return "NORTH";

    case EAST:
      return "EAST";

    case SOUTH:
      return "SOUTH";

    case WEST:
      return "WEST";

    default:
      return "NAN";
    }
}

void
init_symbols (void)
{
  if (support_utf8 ())
    {
      S_CLUB = "♣️";
      S_DIAMOND = "♦️";
      S_HEART = "♥️";
      S_SPADE = "♠️";
    }
}

const char *
color_to_string (color_t color)
{
  switch (color)
    {
    case CLUB:
      return S_CLUB;
      break;

    case DIAMOND:
      return S_DIAMOND;
      break;

    case HEART:
      return S_HEART;
      break;

    case SPADE:
      return S_SPADE;
      break;

    case NO_TRUMP:
      return S_NO_TRUMP;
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

void
print_hand (hand_t hand)
{
  for (color_t color = CLUB; color <= SPADE; color++)
    {
      if (hand.suits[color] != 0)
        {
          fprintf (stdout, "%s :", color_to_string (color));
          for (value_t value = TWO; value <= ACE; value++)
            {

              if (hand.suits[color] & (1 << (value - 2)))
                {
                  fprintf (stdout, " %s", value_to_string (value));
                }
            }
          fprintf (stdout, "\n");
        }
    }
}

void
print_card (card_t card)
{
  fprintf (stdout, "%s %s\n", value_to_string (card.value),
           color_to_string (card.color));
}

int
parse_card (char *str, card_t *card)
{
  size_t len = strlen (str);
  if (len < 2 || len > 3)
    return 0;

  char val_part[3] = { 0 };
  char suit_char;

  if (len == 3)
    {
      strncpy (val_part, str, 2);
      suit_char = str[2];
    }
  else
    {
      val_part[0] = str[0];
      suit_char = str[1];
    }

  if (strcmp (val_part, "J") == 0)
    card->value = JACK;
  else if (strcmp (val_part, "Q") == 0)
    card->value = QUEEN;
  else if (strcmp (val_part, "K") == 0)
    card->value = KING;
  else if (strcmp (val_part, "A") == 0)
    card->value = ACE;
  else
    {
      int v = atoi (val_part);
      if (v >= 2 && v <= 10)
        card->value = v;
      else
        return 0;
    }

  switch (toupper (suit_char))
    {
    case 'H':
      card->color = HEART;
      break;
    case 'D':
      card->color = DIAMOND;
      break;
    case 'C':
      card->color = CLUB;
      break;
    case 'S':
      card->color = SPADE;
      break;
    default:
      return 0;
    }

  return 1;
}

int
parse_bid (char *str, int *level, color_t *strain)
{
  if (strlen (str) < 2)
    return 0;

  /* Level is the first char: '1' to '7' */
  int l = str[0] - '0';
  if (l < 1 || l > 7)
    return 0;
  *level = l;

  /* Strain (Suit) is the rest of the string */
  char *suit_part = str + 1;
  if (strcmp (suit_part, "H") == 0)
    {
      *strain = HEART;
      return 1;
    }
  else if (strcmp (suit_part, "D") == 0)
    {
      *strain = DIAMOND;
      return 1;
    }
  else if (strcmp (suit_part, "C") == 0)
    {
      *strain = CLUB;
      return 1;
    }
  else if (strcmp (suit_part, "S") == 0)
    {
      *strain = SPADE;
      return 1;
    }
  else if (strcmp (suit_part, "NT") == 0)
    {
      *strain = NO_TRUMP;
      return 1;
    }

  return 0;
}

int
tokenize (char *line, char **argv)
{
  int argc = 0;
  char *token = strtok (line, " \n");
  while (token && argc < MAX_ARGS - 1)
    {
      argv[argc++] = token;
      token = strtok (NULL, " \n");
    }
  argv[argc] = NULL;
  return argc;
}