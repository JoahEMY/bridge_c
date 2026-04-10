#include "utils/utils.h"
#include "ui/cli/command.h"
#include "utils/i18n.h"

// ============================================================================
// CLI
// ============================================================================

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

void
init_symbols (config_info_t *config)
{
  if (support_utf8 ())
    {
      S_CLUB = "♣️";
      S_DIAMOND = "♦️";
      S_HEART = "♥️";
      S_SPADE = "♠️";
      if (config && config->verbose)
        {
          printf ("[INFO] UTF-8 detected. Using graphical suit symbols.\n");
        }
    }
  else
    {
      if (config && config->verbose)
        printf (
            "[INFO] UTF-8 not supported. Falling back to ASCII (C,D,H,S).\n");
    }
}

char *
direction_to_string (direction_t direction)
{
  switch (direction)
    {
    case NORTH:
      return _ ("NORTH");

    case EAST:
      return _ ("EAST");

    case SOUTH:
      return _ ("SOUTH");

    case WEST:
      return _ ("WEST");

    default:
      return "NAN";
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

char *
bid_to_string (bid_t bid)
{
  switch (bid.type)
    {
    case BID_CALL:
      char buf[64];
      snprintf (buf, sizeof (buf), "%d %s", bid.level,
                color_to_string (bid.strain));
      char *msg = buf;
      return msg;
      break;
    case BID_PASS:
      return "PASS";
      break;
    case BID_DOUBLE:
      return "DOUBLE";
      break;
    case BID_REDOUBLE:
      return "REDOUBLE";
      break;
    default:
      return "UNKNOWN BID";
      break;
    }
}

void
print_hand (hand_t hand)
{
  for (int c = SPADE; c >= CLUB; c--)
    {
      color_t color = (color_t)c;
      if (hand.suits[color] != 0)
        {
          fprintf (stdout, "%s :", color_to_string (color));
          for (int v = ACE; v >= TWO; v--)
            {
              if (hand.suits[color] & (1 << (v - 2)))
                {
                  fprintf (stdout, " %s", value_to_string ((value_t)v));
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
parse_card (char *play, card_t *played_card, config_info_t *config)
{
  if (!play || !played_card)
    return 0;

  size_t len = strlen (play);
  if (len < 2 || len > 3)
    {
      if (config && config->settings.debug)
        fprintf (stdout, "[DEBUG] parse_card: '%s' invalid length\n", play);
      return 0;
    }

  /* 1. Parse Value */
  value_t val = 0;
  int suit_index = 1;

  if (isdigit (play[0]))
    {
      if (play[0] == '1' && play[1] == '0')
        {
          val = (value_t)10;
          suit_index = 2;
        }
      else
        {
          val = (value_t)(play[0] - '0');
        }
    }
  else
    {
      switch (toupper (play[0]))
        {
        case 'J':
          val = JACK;
          break;
        case 'Q':
          val = QUEEN;
          break;
        case 'K':
          val = KING;
          break;
        case 'A':
          val = ACE;
          break;
        default:
          val = 0;
          break;
        }
    }

  // Validation of the value (cards start at 2)
  if (val < 2 || val > 14)
    {
      if (config && config->settings.debug)
        fprintf (stdout, "[DEBUG] parse_card: '%s' invalid value\n", play);
      return 0;
    }

  /* 2. Parse Suit */
  char suit_char = toupper (play[suit_index]);
  color_t col;
  int success = 1;

  switch (suit_char)
    {
    case 'H':
      col = HEART;
      break;
    case 'D':
      col = DIAMOND;
      break;
    case 'C':
      col = CLUB;
      break;
    case 'S':
      col = SPADE;
      break;
    default:
      success = 0;
      break;
    }

  if (success)
    {
      played_card->value = val;
      played_card->color = col;
    }

  /* 3. Debug Output */
  if (config && config->settings.debug)
    {
      if (success)
        fprintf (stdout, "[DEBUG] parse_card: '%s' OK (V:%d, C:%d)\n", play,
                 val, col);
      else
        fprintf (stdout, "[DEBUG] parse_card: '%s' invalid suit '%c'\n", play,
                 suit_char);
    }

  return success;
}

int
parse_bid (char *str, int *level, color_t *strain, config_info_t *config)
{
  if (!str)
    return 0;

  if (strlen (str) < 2)
    {
      if (config && config->settings.debug)
        fprintf (stdout, "[DEBUG] parse_bid: '%s' too short\n", str);
      return 0;
    }

  /* Level is the first char: '1' to '7' */
  int l = str[0] - '0';
  if (l < 1 || l > 7)
    {
      if (config && config->settings.debug)
        fprintf (stdout, "[DEBUG] parse_bid: invalid level '%c'\n", str[0]);
      return 0;
    }
  *level = l;

  /* Strain (Suit) is the rest of the string */
  char *suit_part = str + 1;
  int success = 1;

  if (strcmp (suit_part, "H") == 0)
    *strain = HEART;
  else if (strcmp (suit_part, "D") == 0)
    *strain = DIAMOND;
  else if (strcmp (suit_part, "C") == 0)
    *strain = CLUB;
  else if (strcmp (suit_part, "S") == 0)
    *strain = SPADE;
  else if (strcmp (suit_part, "NT") == 0)
    *strain = NO_TRUMP;
  else
    {
      success = 0;
    }

  if (config && config->settings.debug)
    {
      if (success)
        fprintf (stdout, "[DEBUG] parse_bid: '%s' OK (Level %d, Strain %d)\n",
                 str, *level, *strain);
      else
        fprintf (stdout, "[DEBUG] parse_bid: '%s' invalid strain '%s'\n", str,
                 suit_part);
    }

  return success;
}

int
tokenize (char *line, char **argv, const char *separators,
          config_info_t *config)
{
  // Safety check for pointer
  if (!config)
    return 0;

  // VERBOSE: Just acknowledge that we are processing a line
  if (config->verbose && line && line[0] != '\0')
    {
      fprintf (stdout, "[INFO] Processing command line...\n");
    }

  // DEBUG: Show exactly what was received before strtok modifies it
  if (config->settings.debug)
    {
      fprintf (stdout, "[DEBUG] Tokenize: Raw input '%s'\n", line);
    }

  int argc = 0;
  char *token = strtok (line, separators);

  while (token && argc < MAX_ARGS - 1)
    {
      argv[argc++] = token;
      token = strtok (NULL, separators);
    }
  argv[argc] = NULL;

  // DEBUG: Show the resulting tokens
  if (config->settings.debug)
    {
      fprintf (stdout, "[DEBUG] Tokenize: Found %d tokens:", argc);
      for (int i = 0; i < argc; i++)
        {
          fprintf (stdout, " [%s]%s", argv[i], (i == argc - 1) ? "" : ",");
        }
      fprintf (stdout, "\n");
    }

  return argc;
}

// ============================================================================
// GUI
// ============================================================================

card_t *
get_card_list_from_hand (hand_t hand, config_info_t *config)
{
  int num_card = hand_count (&hand);
  if (config && config->settings.debug)
    printf ("[DEBUG] Extracting %d cards from hand to list\n", num_card);

  card_t *card_list = malloc (num_card * sizeof (card_t));
  if (!card_list && config->settings.debug)
    fprintf (stderr, "[ERROR] Malloc failed in get_card_list_from_hand\n");
  int index = 0;

  for (color_t color = CLUB; color <= SPADE; color++)
    {
      if (hand.suits[color] != 0)
        {
          for (value_t value = TWO; value <= ACE; value++)
            {
              if (hand.suits[color] & (1 << (value - 2)))
                {
                  card_list[index++] = card_create (color, value);
                }
            }
        }
    }
  return card_list;
}

char *
get_suit_full_name (color_t color)
{
  switch (color)
    {
    case CLUB:
      return "club";
      break;
    case DIAMOND:
      return "diamond";
      break;
    case HEART:
      return "heart";
      break;
    case SPADE:
      return "spade";
      break;

    default:
      return "NAN";
      break;
    }
}

GtkWidget *
create_card_from_png (const char *suit, const char *value,
                      config_info_t *config)
{
  char path[256];

  if (config && config->verbose)
    printf ("[INFO] Loading asset for %s of %s\n", value, suit);

  // On construit le chemin, ex: "assets/spade/A.png"
  snprintf (path, sizeof (path), "../data/assets/img/card/%s/%s.png", suit,
            value);

  if (config && config->settings.debug)
    printf ("[DEBUG] Full path: %s\n", path);

  GtkWidget *picture = gtk_picture_new_for_filename (path);

  gtk_widget_set_size_request (picture, 80, 120);
  gtk_picture_set_content_fit (GTK_PICTURE (picture),
                               GTK_CONTENT_FIT_SCALE_DOWN);
  gtk_picture_set_can_shrink (GTK_PICTURE (picture), TRUE);

  gtk_widget_set_halign (picture, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (picture, GTK_ALIGN_CENTER);

  return picture;
}

void
clear_container (GtkWidget *container)
{
  GtkWidget *child;
  // On récupère le premier enfant, et tant qu'il y en a un, on le supprime
  if (container)
    {

      while ((child = gtk_widget_get_first_child (container)) != NULL)
        {
          // Si c'est une Box
          if (GTK_IS_BOX (container))
            {
              gtk_box_remove (GTK_BOX (container), child);
            }
          // Si c'est une Grid
          else if (GTK_IS_GRID (container))
            {
              gtk_grid_remove (GTK_GRID (container), child);
            }
        }
    }
}

// ============================================================================
// NETWORK
// ============================================================================

void
parse_join_address (const char *input, config_info_t *config)
{
  // On cherche le caractère ':'
  char *colon = strchr (input, ':');

  if (colon == NULL)
    {
      // Pas de ':', on prend l'adresse telle quelle et on met un port par
      // défaut
      config->server_addr = g_strdup (input);
      config->server_port = 12345; // Ton port par défaut
      if (config->verbose)
        printf ("[INFO] No port specified, using default port : %d\n",
                config->server_port);
    }
  else
    {
      // On calcule la longueur de l'adresse (tout ce qui est avant le ':')
      size_t addr_len = colon - input;
      config->server_addr = g_strndup (input, addr_len);

      // Le port est juste après le ':'
      config->server_port = atoi (colon + 1);
    }

  if (config->settings.debug)
    {
      printf ("[DEBUG] Parsing Join: Addr='%s', Port=%d\n",
              config->server_addr, config->server_port);
    }
}

direction_t
get_relative_position (direction_t target_abs, direction_t me_abs)
{
  // On calcule l'écart et on le décale pour que "me_abs" tombe sur SOUTH (1)
  // Formule : (PositionCible - MaPosition + PositionSouhaitée) % 4
  return (target_abs - me_abs + 2 + 4) % 4;
}

const char *
relative_direction_to_string (direction_t relative_pos)
{
  switch (relative_pos)
    {
    case NORTH:
      return "NORD (Partenaire)";
    case EAST:
      return "EST (Droite)";
    case SOUTH:
      return "SOUTH (Moi)";
    case WEST:
      return "OUEST (Gauche)";
    default:
      return "Inconnu";
    }
}