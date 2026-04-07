#define _POSIX_C_SOURCE 200809L
/**
 * @file save.c
 * @brief Core implementation of the Bridge Persistence system (F21-F25).
 */

#include "core/save.h"
#include "core/bidding.h"
#include "core/card.h"
#include "core/format.h"
#include "core/game.h"
#include "core/history.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Internal State Machine Enums & Forward Declarations
 * ============================================================================
 */
typedef enum parse_section
{
  SECTION_NONE,
  SECTION_SETTINGS,
  SECTION_GAME,
  SECTION_HISTORY
} parse_section_t;

/* Helper context to track line numbers and multi-line comments */
typedef struct parse_context
{
  int line_num;
  bool in_block_comment;
  parse_section_t current_section;
} parse_context_t;

typedef enum parse_game_state
{
  GAME_STATE_EXPECT_CURRENT_PLAYER,
  GAME_STATE_EXPECT_HAND_DIR,
  GAME_STATE_EXPECT_SUIT_S,
  GAME_STATE_EXPECT_SUIT_H,
  GAME_STATE_EXPECT_SUIT_D,
  GAME_STATE_EXPECT_SUIT_C,
  GAME_STATE_EXPECT_DEALER,
  GAME_STATE_EXPECT_VULNERABILITY,
  GAME_STATE_EXPECT_PHASE,
  GAME_STATE_EXPECT_BIDDING,
  GAME_STATE_EXPECT_CONTRACT,
  GAME_STATE_EXPECT_DOUBLED,
  GAME_STATE_EXPECT_TRICKS_NS,
  GAME_STATE_EXPECT_TRICKS_EW,
  GAME_STATE_EXPECT_OPTIONAL,
} parse_game_state_t;

typedef struct parse_game_ctx
{
  parse_game_state_t state;
  int hands_parsed;
  direction_t current_hand_dir;
  uint64_t seen_cards; /* Bitmask to detect duplicate cards [0-51] */
} parse_game_ctx_t;

static bool sanitize_line (char *line, parse_context_t *ctx);
static bool parse_settings_line (game_t *state, const char *line,
                                 int line_num);
static bool parse_game_line (game_t *state, const char *line,
                             parse_game_ctx_t *ctx, int line_num);

/* ============================================================================
 * Scalar Parsers (string-based, must come before token helpers)
 * ============================================================================
 */

static bool
parse_dir_str (const char *str, direction_t *d)
{
  if (strcmp (str, "North") == 0)
    {
      *d = NORTH;
      return true;
    }
  if (strcmp (str, "East") == 0)
    {
      *d = EAST;
      return true;
    }
  if (strcmp (str, "South") == 0)
    {
      *d = SOUTH;
      return true;
    }
  if (strcmp (str, "West") == 0)
    {
      *d = WEST;
      return true;
    }
  return false;
}

static bool
parse_suit_str (const char *str, color_t *c)
{
  if (strcmp (str, "C") == 0)
    {
      *c = CLUB;
      return true;
    }
  if (strcmp (str, "D") == 0)
    {
      *c = DIAMOND;
      return true;
    }
  if (strcmp (str, "H") == 0)
    {
      *c = HEART;
      return true;
    }
  if (strcmp (str, "S") == 0)
    {
      *c = SPADE;
      return true;
    }
  if (strcmp (str, "NT") == 0)
    {
      *c = NO_TRUMP;
      return true;
    }
  return false;
}

static bool
parse_card_val (const char *str, value_t *v)
{
  if (strcmp (str, "J") == 0)
    {
      *v = JACK;
      return true;
    }
  if (strcmp (str, "Q") == 0)
    {
      *v = QUEEN;
      return true;
    }
  if (strcmp (str, "K") == 0)
    {
      *v = KING;
      return true;
    }
  if (strcmp (str, "A") == 0)
    {
      *v = ACE;
      return true;
    }
  char *endptr;
  long val = strtol (str, &endptr, 10);
  if (endptr == str || *endptr != '\0')
    return false; /* not a valid number or trailing garbage */
  if (val >= 2 && val <= 10)
    {
      *v = (value_t)val;
      return true;
    }
  return false;
}

/* ============================================================================
 * Internal Parsing Helpers
 * ============================================================================
 */

/**
 * @brief Parse a direction character ('N','E','S','W') into a direction_t.
 * @return true on success, false if the character is unrecognized.
 */
static bool
parse_dir_char (char c, direction_t *d)
{
  switch (c)
    {
    case 'N':
      *d = NORTH;
      return true;
    case 'E':
      *d = EAST;
      return true;
    case 'S':
      *d = SOUTH;
      return true;
    case 'W':
      *d = WEST;
      return true;
    default:
      return false;
    }
}

/**
 * @brief Parse a suit character ('S','H','D','C') into a color_t.
 * @return true on success, false if the character is unrecognized.
 */
static bool
parse_color_char (char c, color_t *col)
{
  switch (c)
    {
    case 'S':
      *col = SPADE;
      return true;
    case 'H':
      *col = HEART;
      return true;
    case 'D':
      *col = DIAMOND;
      return true;
    case 'C':
      *col = CLUB;
      return true;
    default:
      return false;
    }
}

/**
 * @brief Mark a card as seen in the bitmask.
 * @return true if it's a new card, false if it was already seen (duplicate).
 */
static bool
mark_card_seen (uint64_t *mask, card_t c)
{
  if (c.id < 0 || c.id >= 52)
    return false;
  uint64_t bit = 1ULL << c.id;
  if (*mask & bit)
    return false; /* Duplicate found */
  *mask |= bit;
  return true;
}

/**
 * @brief Parse a compact card token of the form "DIR:VALSUIT" (e.g. "W:7H").
 *
 * Expects token[0] to be a direction char, token[1] == ':', then the value
 * string (e.g. "A", "10") followed by the suit char as the last character.
 *
 * @param token   Null-terminated string to parse.
 * @param d       Output direction.
 * @param c       Output card (id == -1 on failure to parse card fields).
 * @param mask    Bitmask to update (optional).
 * @return true if the entire token was parsed successfully, false otherwise.
 */
static bool
parse_compact_card_token (const char *token, direction_t *d, card_t *c,
                          uint64_t *mask)
{
  if (!token || !d || !c)
    return false;

  if (!parse_dir_char (token[0], d))
    return false;

  if (token[1] != ':')
    return false;

  const char *inner = token + 2;
  size_t inner_len = strlen (inner);
  if (inner_len < 2)
    return false;

  /* Value portion (everything before last char) must fit in val_str. */
  size_t val_len = inner_len - 1;
  if (val_len >= 4)
    return false; /* malformed token */

  /* Last char is the suit, everything before it is the value string. */
  char suit_char = inner[inner_len - 1];
  char val_str[4] = { 0 };
  memcpy (val_str, inner, val_len);
  val_str[val_len] = '\0';

  color_t color;
  if (!parse_color_char (suit_char, &color))
    return false;

  value_t val;
  if (!parse_card_val (val_str, &val))
    return false;

  *c = card_create (color, val);
  if (mask && !mark_card_seen (mask, *c))
    {
      fprintf (stderr, "Duplicate card detected: %s\n", token);
      return false;
    }
  return true;
}

/**
 * @brief Parse a hand suit line of the form "X: [vals...]" and add the parsed
 * cards to the given hand.
 *
 * @param line           Sanitized input line.
 * @param expected_color Color matching the expected suit prefix
 * ('S','H','D','C').
 * @param line_num       Line number for error messages.
 * @param hand           Destination hand to populate.
 * @return true on success, false if the prefix doesn't match or a card value
 *         is invalid.
 */
static bool
parse_suit_line (const char *line, color_t expected_color, int line_num,
                 hand_t *hand, uint64_t *mask)
{
  char suit_pfx[3];
  suit_pfx[0] = card_color_to_char (expected_color);
  suit_pfx[1] = ':';
  suit_pfx[2] = '\0';

  if (strncmp (line, suit_pfx, 2) != 0)
    {
      fprintf (stderr, "Line %d: Expected '%s', got '%s'\n", line_num,
               suit_pfx, line);
      return false;
    }

  const char *cards_str = line + 2;
  if (*cards_str == ' ')
    cards_str++;

  char buffer[256];
  size_t len = strlen (cards_str);
  if (len >= sizeof (buffer))
    {
      fprintf (stderr, "Line %d: Line too long for card buffer\n", line_num);
      return false;
    }
  strncpy (buffer, cards_str, sizeof (buffer) - 1);
  buffer[sizeof (buffer) - 1] = '\0';

  char *token = strtok (buffer, " ");
  while (token)
    {
      if (strcmp (token, "_") != 0)
        {
          value_t v;
          if (!parse_card_val (token, &v))
            {
              fprintf (stderr, "Line %d: Invalid card value '%s'\n", line_num,
                       token);
              return false;
            }
          card_t c = card_create (expected_color, v);
          if (mask && !mark_card_seen (mask, c))
            {
              fprintf (stderr,
                       "Line %d: Duplicate card %s%c detected. Fatal error.\n",
                       line_num, token, card_color_to_char (expected_color));
              return false;
            }
          hand_add_card (hand, c);
        }
      token = strtok (NULL, " ");
    }

  return true;
}
/**
 * @brief Write the 4 suit lines of a hand snapshot (hand_t) to a file.
 *
 * Same output format as write_suits_from_player, but reads from a hand_t
 * directly (used for InitialHands).
 */
static void
write_suits_from_hand (FILE *f, const hand_t *h)
{
  for (int c_int = SPADE; c_int >= CLUB; c_int--)
    {
      color_t color = (color_t)c_int;
      fprintf (f, " %c:", card_color_to_char (color));

      bool has_cards = false;
      for (int v_int = ACE; v_int >= TWO; v_int--)
        {
          value_t val = (value_t)v_int;
          if (hand_has_card (h, card_create (color, val)))
            {
              fprintf (f, " %s", card_val_to_str (val));
              has_cards = true;
            }
        }

      if (!has_cards)
        fprintf (f, " _ _ _");

      fprintf (f, "\n");
    }
}

/* ============================================================================
 * Settings Write/Parsing
 * ============================================================================
 */

static void
write_settings (FILE *f, const game_t *state)
{
  const settings_t *s = &state->settings;
  fprintf (f, "[settings]\n");
  fprintf (f, "debug=%s\n", s->debug ? "true" : "false");
  fprintf (f, "random-seed=%u\n", s->random_seed);
  fprintf (f, "ai-time=%d\n", s->ai_time);

  const char *mode_str = "expectiminimax";
  if (s->ai_mode == AI_RANDOM)
    mode_str = "random";
  else if (s->ai_mode == AI_PIMC)
    mode_str = "pimc";
  fprintf (f, "ai-mode=%s\n", mode_str);
  if (s->shuffle_algo[0] != '\0')
    fprintf (f, "shuffle-algo=%s\n", s->shuffle_algo);
  if (s->ai_expecti_depth > 0)
    fprintf (f, "ai-expecti-depth=%d\n", s->ai_expecti_depth);
  if (s->ai_pimc_samples > 0)
    fprintf (f, "ai-pimc-samples=%d\n", s->ai_pimc_samples);
  if (s->ai_expecti_scoring[0] != '\0')
    fprintf (f, "ai-expecti-scoring=%s\n", s->ai_expecti_scoring);

  /* AI players (F10) */
  char ai_buf[5] = "";
  int ai_len = 0;
  if (state->player_list[NORTH].is_ai)
    ai_buf[ai_len++] = 'N';
  if (state->player_list[SOUTH].is_ai)
    ai_buf[ai_len++] = 'S';
  if (state->player_list[EAST].is_ai)
    ai_buf[ai_len++] = 'E';
  if (state->player_list[WEST].is_ai)
    ai_buf[ai_len++] = 'W';
  ai_buf[ai_len] = '\0';
  fprintf (f, "ai-players=%s\n", ai_len > 0 ? ai_buf : "None");

  fprintf (f, "\n");
}

static void write_game (FILE *f, const game_t *state);
static void write_history (FILE *f, const game_t *state);

bool
save_to_file (const game_t *state, const char *filename)
{
  if (!state || !filename)
    return false;

  FILE *f = fopen (filename, "w");
  if (!f)
    return false;

  fprintf (f, "{ Generated by Bridge-C }\n\n");

  write_settings (f, state);
  write_game (f, state);
  write_history (f, state);

  fclose (f);
  return true;
}

/* ============================================================================
 * Game Section Writer
 * ============================================================================
 */

static void
write_game (FILE *f, const game_t *state)
{
  fprintf (f, "[game]\n");
  fprintf (f, "%s\n\n", dir_to_str (state->current_player));

  for (int i = 0; i < 4; i++)
    {
      direction_t d = (direction_t)i;
      fprintf (f, "%s\n", dir_to_str (d));
      write_suits_from_hand (f, &state->initial_hands[d]);
    }
  fprintf (f, "\n");

  fprintf (f, "Dealer: %s\n", dir_to_str (state->dealer));

  const char *vuln_str = "None";
  if (state->vulnerability == VULN_NS)
    vuln_str = "NS";
  else if (state->vulnerability == VULN_EW)
    vuln_str = "EW";
  else if (state->vulnerability == VULN_ALL)
    vuln_str = "All";
  fprintf (f, "Vulnerability: %s\n", vuln_str);

  const char *phase_str;
  if (state->phase == PHASE_BIDDING)
    phase_str = "bidding";
  else if (state->phase == PHASE_FINISHED)
    phase_str = "finished";
  else
    phase_str = "playing";
  fprintf (f, "Phase: %s\n", phase_str);

  fprintf (f, "Bidding:");
  for (int i = 0; i < state->bid_count; i++)
    {
      switch (state->bids[i].type)
        {
        case BID_PASS:
          fprintf (f, " P");
          break;
        case BID_DOUBLE:
          fprintf (f, " X");
          break;
        case BID_REDOUBLE:
          fprintf (f, " XX");
          break;
        case BID_CALL:
          fprintf (f, " %d%s", state->bids[i].level,
                   trump_to_str (state->bids[i].strain));
          break;
        }
    }
  if (state->bid_count == 0)
    fprintf (f, " None");
  fprintf (f, "\n");

  if (state->phase == PHASE_BIDDING)
    {
      /* Auction still in progress: no contract or tricks to write yet. */
    }
  else if (state->contract_level > 0)
    {
      fprintf (f, "Contract: %d%s / %s\n", state->contract_level,
               trump_to_str (state->trump), dir_to_str (state->declarer));

      const char *doubled_str = "no";
      for (int i = state->bid_count - 1; i >= 0; i--)
        {
          if (state->bids[i].type == BID_CALL)
            break;
          if (state->bids[i].type == BID_DOUBLE)
            {
              doubled_str = "X";
              break;
            }
          if (state->bids[i].type == BID_REDOUBLE)
            {
              doubled_str = "XX";
              break;
            }
        }
      fprintf (f, "Doubled: %s\n", doubled_str);

      int ns = game_get_tricks_won (state, NORTH)
               + game_get_tricks_won (state, SOUTH);
      int ew = game_get_tricks_won (state, EAST)
               + game_get_tricks_won (state, WEST);
      fprintf (f, "Tricks-NS: %d\n", ns);
      fprintf (f, "Tricks-EW: %d\n", ew);
    }
  else
    {
      /* Passed out: auction ended with no contract. */
      fprintf (f, "Contract: Pass\n");
      fprintf (f, "Tricks-NS: 0\n");
      fprintf (f, "Tricks-EW: 0\n");
    }

  /* Optional trick in progress */
  if (state->phase == PHASE_PLAY)
    {
      int cards_played
          = (state->current_player - state->current_trick.leader + 4) % 4;
      /* Only write CurrentTrick if the leader's card is actually valid
       * (id != -1), i.e. the trick has really started. */
      bool trick_in_progress
          = (cards_played > 0)
            && (state->current_trick.cards[state->current_trick.leader].id
                != -1);
      if (trick_in_progress)
        {
          fprintf (f, "CurrentTrick:");
          for (int i = 0; i < cards_played; i++)
            {
              direction_t p
                  = (direction_t)((state->current_trick.leader + i) % 4);
              card_t c = state->current_trick.cards[p];
              fprintf (f, " %c:%s%c", dir_to_char (p),
                       card_val_to_str (c.value),
                       card_color_to_char (c.color));
            }
          fprintf (f, "\n");

          card_t lead_card
              = state->current_trick.cards[state->current_trick.leader];
          fprintf (f, "LeadSuit: %c\n", card_color_to_char (lead_card.color));
        }

      if (cards_played == 0 && state->played_trick_count == 0)
        {
          fprintf (f, "Dummy: %s / hidden\n", dir_to_str (state->dummy));
        }
      else
        {
          fprintf (f, "Dummy: %s / visible\n", dir_to_str (state->dummy));
        }
    }

  fprintf (f, "\n");
}

static void
write_history (FILE *f, const game_t *state)
{
  /* Write HISTORY section (delegated to history.c) */
  history_write (f, state, 1);
}

/* ============================================================================
 * Line Sanitizer
 * ============================================================================
 */

/**
 * @brief Removes comments and trims whitespace from a line.
 *
 * Handles inline '#' comments and block '{' '}' comments (F22).
 * Modifies 'line' in-place.
 *
 * @return false if the line is entirely empty or commented out, true if there
 * is actual content.
 */
static bool
sanitize_line (char *line, parse_context_t *ctx)
{
  if (!line)
    return false;

  int read_idx = 0;
  int write_idx = 0;

  while (line[read_idx] != '\0' && line[read_idx] != '\n'
         && line[read_idx] != '\r')
    {
      if (ctx->in_block_comment)
        {
          if (line[read_idx] == '}')
            ctx->in_block_comment = false;
          read_idx++;
          continue;
        }

      if (line[read_idx] == '{')
        {
          ctx->in_block_comment = true;
          read_idx++;
          continue;
        }

      if (line[read_idx] == '#')
        break; /* Ignore rest of line */

      /* Preserve valid characters, but we can compress spaces if preferred.
       * For now, just copy everything not in a comment. */
      line[write_idx++] = line[read_idx++];
    }

  line[write_idx] = '\0';

  /* Right-trim spaces */
  while (write_idx > 0 && isspace ((unsigned char)line[write_idx - 1]))
    {
      write_idx--;
      line[write_idx] = '\0';
    }

  /* Left-trim spaces */
  int start = 0;
  while (isspace ((unsigned char)line[start]))
    start++;

  if (start > 0)
    {
      int i = 0;
      while (line[start + i] != '\0')
        {
          line[i] = line[start + i];
          i++;
        }
      line[i] = '\0';
    }

  /* Remove carriage returns (\r) that may appear in Windows-style line endings
   */
  write_idx = 0;
  int compact_idx = 0;
  while (line[write_idx] != '\0')
    {
      if (line[write_idx] != '\r')
        line[compact_idx++] = line[write_idx];
      write_idx++;
    }
  line[compact_idx] = '\0';

  return (line[0] != '\0');
}

/* ============================================================================
 * Settings Parser
 * ============================================================================
 */

/**
 * @brief Parse a line within the [settings] section
 */
static bool
parse_settings_line (game_t *state, const char *line, int line_num)
{
  char key[65];
  char value[65];

  /* Look exactly for the "key=value" pattern */
  if (sscanf (line, "%63[^=]=%63s", key, value) != 2)
    {
      /* If the line doesn't match the format, report it.
       * Following strict rules, we return false for a fatal error. */
      fprintf (stderr,
               "Line %d: Error parse_settings: Invalid format -> '%s'\n",
               line_num, line);
      return false;
    }

  if (strcmp (key, "debug") == 0)
    {
      if (strcmp (value, "true") == 0)
        state->settings.debug = true;
      else if (strcmp (value, "false") == 0)
        state->settings.debug = false;
      else
        {
          fprintf (stderr, "Line %d: Invalid boolean for debug '%s'\n",
                   line_num, value);
          return false;
        }
    }
  else if (strcmp (key, "random-seed") == 0)
    {
      char *endptr;
      long long long_val = strtoll (value, &endptr, 10);
      if (endptr == value || *endptr != '\0' || long_val < 0
          || long_val > 4294967295LL)
        {
          fprintf (stderr, "Line %d: Invalid random-seed '%s'\n", line_num,
                   value);
          return false;
        }
      state->settings.random_seed = (unsigned int)long_val;
    }
  else if (strcmp (key, "ai-time") == 0)
    {
      char *endptr_time;
      long time = strtol (value, &endptr_time, 10);
      if (endptr_time == value || *endptr_time != '\0' || time <= 0
          || time > INT_MAX)
        {
          fprintf (stderr, "Line %d: Invalid ai-time '%s'\n", line_num, value);
          return false;
        }
      state->settings.ai_time = (int)time;
    }
  else if (strcmp (key, "ai-mode") == 0)
    {
      if (strcmp (value, "expectiminimax") == 0)
        state->settings.ai_mode = AI_EXPECTIMINIMAX;
      else if (strcmp (value, "pimc") == 0)
        state->settings.ai_mode = AI_PIMC;
      else if (strcmp (value, "random") == 0)
        state->settings.ai_mode = AI_RANDOM;
      else
        {
          fprintf (stderr, "Line %d: Invalid ai-mode '%s'\n", line_num, value);
          return false;
        }
    }
  else if (strcmp (key, "shuffle-algo") == 0)
    {
      strncpy (state->settings.shuffle_algo, value,
               sizeof (state->settings.shuffle_algo) - 1);
      state->settings.shuffle_algo[sizeof (state->settings.shuffle_algo) - 1]
          = '\0';
    }
  else if (strcmp (key, "ai-expecti-depth") == 0)
    {
      char *endptr_depth;
      long depth = strtol (value, &endptr_depth, 10);
      if (endptr_depth == value || *endptr_depth != '\0' || depth <= 0
          || depth > INT_MAX)
        {
          fprintf (stderr, "Line %d: Invalid ai-expecti-depth '%s'\n",
                   line_num, value);
          return false;
        }
      state->settings.ai_expecti_depth = (int)depth;
    }
  else if (strcmp (key, "ai-pimc-samples") == 0)
    {
      char *endptr_samples;
      long samples = strtol (value, &endptr_samples, 10);
      if (endptr_samples == value || *endptr_samples != '\0' || samples <= 0
          || samples > INT_MAX)
        {
          fprintf (stderr, "Line %d: Invalid ai-pimc-samples '%s'\n", line_num,
                   value);
          return false;
        }
      state->settings.ai_pimc_samples = (int)samples;
    }
  else if (strcmp (key, "ai-expecti-scoring") == 0)
    {
      strncpy (state->settings.ai_expecti_scoring, value,
               sizeof (state->settings.ai_expecti_scoring) - 1);
      state->settings
          .ai_expecti_scoring[sizeof (state->settings.ai_expecti_scoring) - 1]
          = '\0';
    }
  else if (strcmp (key, "ai-players") == 0)
    {
      if (strcmp (value, "None") != 0)
        {
          state->player_list[NORTH].is_ai = (strchr (value, 'N') != NULL);
          state->player_list[SOUTH].is_ai = (strchr (value, 'S') != NULL);
          state->player_list[EAST].is_ai = (strchr (value, 'E') != NULL);
          state->player_list[WEST].is_ai = (strchr (value, 'W') != NULL);
        }
    }
  else
    {
      /* Unknown key: warn but don't fail the save loading for this */
      fprintf (stderr, "Warning: Unknown setting key ignored -> '%s'\n", key);
    }

  return true;
}

/* ============================================================================
 * Game Section Parser (state machine)
 * ============================================================================
 */

/**
 * @brief Returns the color_t corresponding to the current SUIT sub-state.
 *
 * Works for both EXPECT_SUIT_* and EXPECT_INITIAL_SUIT_* states; the caller
 * provides the base state (GAME_STATE_EXPECT_SUIT_S or
 * GAME_STATE_EXPECT_INITIAL_SUIT_S) and the delta is computed from there.
 */
static color_t
suit_state_to_color (parse_game_state_t state, parse_game_state_t base_s)
{
  int delta = state - base_s; /* 0=S, 1=H, 2=D, 3=C */
  switch (delta)
    {
    case 0:
      return SPADE;
    case 1:
      return HEART;
    case 2:
      return DIAMOND;
    default:
      return CLUB;
    }
}

/**
 * @brief Parse a line within the [game] section using a state machine
 */
static bool
parse_game_line (game_t *state, const char *line, parse_game_ctx_t *ctx,
                 int line_num)
{
  switch (ctx->state)
    {
    case GAME_STATE_EXPECT_CURRENT_PLAYER:
      if (!parse_dir_str (line, &state->current_player))
        {
          fprintf (stderr,
                   "Line %d: Expected CurrentPlayer direction, got '%s'\n",
                   line_num, line);
          return false;
        }
      ctx->state = GAME_STATE_EXPECT_HAND_DIR;
      return true;

    case GAME_STATE_EXPECT_HAND_DIR:
      if (!parse_dir_str (line, &ctx->current_hand_dir))
        {
          fprintf (stderr, "Line %d: Expected Hand Direction, got '%s'\n",
                   line_num, line);
          return false;
        }
      ctx->state = GAME_STATE_EXPECT_SUIT_S;
      return true;

    case GAME_STATE_EXPECT_SUIT_S:
    case GAME_STATE_EXPECT_SUIT_H:
    case GAME_STATE_EXPECT_SUIT_D:
    case GAME_STATE_EXPECT_SUIT_C:
      {
        color_t color
            = suit_state_to_color (ctx->state, GAME_STATE_EXPECT_SUIT_S);
        hand_t *hand = &state->player_list[ctx->current_hand_dir].hand;

        if (!parse_suit_line (line, color, line_num, hand, &ctx->seen_cards))
          return false;

        if (ctx->state == GAME_STATE_EXPECT_SUIT_C)
          {
            ctx->hands_parsed++;
            if (ctx->hands_parsed == 4)
              {
                /* All 4 hands parsed: snapshot initial_hands immediately.
                 * This must happen here so PHASE_BIDDING saves (which have no
                 * Tricks lines) also get the snapshot. */
                for (int i = 0; i < 4; i++)
                  state->initial_hands[i] = state->player_list[i].hand;
                ctx->state = GAME_STATE_EXPECT_DEALER;
              }
            else
              ctx->state = GAME_STATE_EXPECT_HAND_DIR;
          }
        else
          {
            ctx->state = (parse_game_state_t)(ctx->state + 1);
          }
        return true;
      }

    case GAME_STATE_EXPECT_DEALER:
      if (strncmp (line, "Dealer: ", 8) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Dealer: ', got '%s'\n",
                   line_num, line);
          return false;
        }
      if (!parse_dir_str (line + 8, &state->dealer))
        {
          fprintf (stderr, "Line %d: Invalid dealer direction '%s'\n",
                   line_num, line + 8);
          return false;
        }
      ctx->state = GAME_STATE_EXPECT_VULNERABILITY;
      return true;

    case GAME_STATE_EXPECT_VULNERABILITY:
      if (strncmp (line, "Vulnerability: ", 15) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Vulnerability: ', got '%s'\n",
                   line_num, line);
          return false;
        }

      const char *vuln_str = line + 15;
      if (strcmp (vuln_str, "None") == 0)
        state->vulnerability = VULN_NONE;
      else if (strcmp (vuln_str, "NS") == 0)
        state->vulnerability = VULN_NS;
      else if (strcmp (vuln_str, "EW") == 0)
        state->vulnerability = VULN_EW;
      else if (strcmp (vuln_str, "All") == 0)
        state->vulnerability = VULN_ALL;
      else
        {
          fprintf (stderr, "Line %d: Invalid Vulnerability '%s'\n", line_num,
                   vuln_str);
          return false;
        }
      ctx->state = GAME_STATE_EXPECT_PHASE;
      return true;

    case GAME_STATE_EXPECT_PHASE:
      if (strncmp (line, "Phase: ", 7) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Phase: ', got '%s'\n", line_num,
                   line);
          return false;
        }

      const char *phase_str = line + 7;
      if (strcmp (phase_str, "bidding") == 0)
        state->phase = PHASE_BIDDING;
      else if (strcmp (phase_str, "playing") == 0)
        state->phase = PHASE_PLAY;
      else if (strcmp (phase_str, "finished") == 0)
        state->phase = PHASE_FINISHED;
      else
        {
          fprintf (stderr, "Line %d: Invalid Phase '%s'\n", line_num,
                   phase_str);
          return false;
        }
      ctx->state = GAME_STATE_EXPECT_BIDDING;
      return true;

    case GAME_STATE_EXPECT_BIDDING:
      if (strncmp (line, "Bidding:", 8) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Bidding:', got '%s'\n",
                   line_num, line);
          return false;
        }

      const char *b_str = line + 8;
      if (*b_str == ' ')
        b_str++;
      if (strcmp (b_str, "None") == 0 || strcmp (b_str, "") == 0)
        {
          state->bid_count = 0;
        }
      else
        {
          char buffer[256];
          strncpy (buffer, b_str, sizeof (buffer) - 1);
          buffer[sizeof (buffer) - 1] = '\0';

          char *token = strtok (buffer, " ");
          state->bid_count = 0;
          direction_t cur_bidder = state->dealer;

          while (token && state->bid_count < BRIDGE_MAX_BIDS)
            {
              bid_t b;
              b.bidder = cur_bidder;
              if (strcmp (token, "P") == 0)
                {
                  b.type = BID_PASS;
                }
              else if (strcmp (token, "X") == 0)
                {
                  b.type = BID_DOUBLE;
                }
              else if (strcmp (token, "XX") == 0)
                {
                  b.type = BID_REDOUBLE;
                }
              else
                {
                  b.type = BID_CALL;
                  b.level = token[0] - '0';
                  if (b.level < 1 || b.level > 7)
                    {
                      fprintf (stderr, "Line %d: Invalid bid level %d\n",
                               line_num, b.level);
                      return false;
                    }
                  if (!parse_suit_str (token + 1, &b.strain))
                    {
                      fprintf (stderr, "Line %d: Invalid bid strain '%s'\n",
                               line_num, token + 1);
                      return false;
                    }
                }

              /* Validate bid sequence legality (F37) */
              if (!bidding_is_valid (state->bids, state->bid_count, b))
                {
                  fprintf (stderr,
                           "Line %d: Illegal bid sequence (bid %d: '%s')\n",
                           line_num, state->bid_count + 1, token);
                  return false;
                }

              state->bids[state->bid_count++] = b;
              cur_bidder = (direction_t)((cur_bidder + 1) % 4);
              token = strtok (NULL, " ");
            }
        }
      ctx->state = GAME_STATE_EXPECT_CONTRACT;
      return true;

    case GAME_STATE_EXPECT_CONTRACT:
      if (strncmp (line, "Contract: ", 10) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Contract: ', got '%s'\n",
                   line_num, line);
          return false;
        }

      const char *c_str = line + 10;
      if (strcmp (c_str, "Pass") == 0)
        {
          state->contract_level = 0;
          ctx->state = GAME_STATE_EXPECT_TRICKS_NS;
        }
      else
        {
          /* "4H / North" or "10H / North" (higher levels not possible in
           * Bridge, but parser should handle the string safely). */
          char level_str[4];
          char suit_str[4];
          char dir_str[10];

          /* Look for "LevelSuit / Direction" */
          if (sscanf (c_str, "%3[0-9]%3s / %9s", level_str, suit_str, dir_str)
              != 3)
            {
              fprintf (stderr, "Line %d: Invalid contract format '%s'\n",
                       line_num, c_str);
              return false;
            }

          char *endptr_cl;
          long level_val = strtol (level_str, &endptr_cl, 10);
          if (*endptr_cl != '\0' || level_val < 1 || level_val > 7)
            {
              fprintf (stderr, "Line %d: Invalid contract level '%s'\n",
                       line_num, level_str);
              return false;
            }

          state->contract_level = (int)level_val;
          if (!parse_suit_str (suit_str, &state->trump))
            {
              fprintf (stderr, "Line %d: Invalid contract suit '%s'\n",
                       line_num, suit_str);
              return false;
            }
          if (!parse_dir_str (dir_str, &state->declarer))
            {
              fprintf (stderr, "Line %d: Invalid contract declarer '%s'\n",
                       line_num, dir_str);
              return false;
            }

          state->dummy = get_partner (state->declarer);
          ctx->state = GAME_STATE_EXPECT_DOUBLED;
        }
      return true;

    case GAME_STATE_EXPECT_DOUBLED:
      if (strncmp (line, "Doubled: ", 9) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Doubled: ', got '%s'\n",
                   line_num, line);
          return false;
        }
      /* The doubled status is derivable from the bids[] array already loaded
       * from the "Bidding:" line. The "Doubled:" field in the file is kept
       * for human readability only and is intentionally not re-parsed. */
      ctx->state = GAME_STATE_EXPECT_TRICKS_NS;
      return true;

    case GAME_STATE_EXPECT_TRICKS_NS:
      if (strncmp (line, "Tricks-NS: ", 11) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Tricks-NS: ', got '%s'\n",
                   line_num, line);
          return false;
        }
      {
        char *endptr_ns;
        long ns_val = strtol (line + 11, &endptr_ns, 10);
        if (endptr_ns == line + 11 || ns_val < 0 || ns_val > 13)
          {
            fprintf (stderr, "Line %d: Invalid Tricks-NS value '%s'\n",
                     line_num, line + 11);
            return false;
          }
        state->player_list[NORTH].tricks_won = (int)ns_val;
      }
      /* Since it's a team game, we just put it on one for now and 0 on SOUTH,
       * or we split. F11 simplified: NORTH+SOUTH = tricks.
       * Putting all on NORTH is safest for game_calculate_score. */
      state->player_list[SOUTH].tricks_won = 0;
      ctx->state = GAME_STATE_EXPECT_TRICKS_EW;
      return true;

    case GAME_STATE_EXPECT_TRICKS_EW:
      if (strncmp (line, "Tricks-EW: ", 11) != 0)
        {
          fprintf (stderr, "Line %d: Expected 'Tricks-EW: ', got '%s'\n",
                   line_num, line);
          return false;
        }
      {
        char *endptr_ew;
        long ew_val = strtol (line + 11, &endptr_ew, 10);
        if (endptr_ew == line + 11 || ew_val < 0 || ew_val > 13)
          {
            fprintf (stderr, "Line %d: Invalid Tricks-EW value '%s'\n",
                     line_num, line + 11);
            return false;
          }
        state->player_list[EAST].tricks_won = (int)ew_val;
      }
      state->player_list[WEST].tricks_won = 0;
      ctx->state = GAME_STATE_EXPECT_OPTIONAL;
      return true;

    case GAME_STATE_EXPECT_OPTIONAL:
      if (strncmp (line, "Dummy: ", 7) == 0)
        {
          char dir_str[10];
          char vis_str[10];
          if (sscanf (line + 7, "%9s / %9s", dir_str, vis_str) == 2)
            {
              parse_dir_str (dir_str, &state->dummy);
            }
        }
      else if (strncmp (line, "CurrentTrick:", 13) == 0)
        {
          /* Format: "CurrentTrick: W:7H N:5H E:JH"
           * Each token is <dir_char>:<val_str><suit_char> */
          const char *p = line + 13;
          if (*p == ' ')
            p++;
          char buf[256];
          strncpy (buf, p, sizeof (buf) - 1);
          buf[sizeof (buf) - 1] = '\0';

          char *token = strtok (buf, " ");
          while (token)
            {
              direction_t d;
              card_t c;
              /* Pass NULL for mask because these cards are already marked
               * 'seen' in the hands. */
              if (parse_compact_card_token (token, &d, &c, NULL))
                {
                  state->current_trick.cards[d] = c;
                  hand_remove_card (&state->player_list[d].hand, c);
                }
              token = strtok (NULL, " ");
            }
        }
      else if (strncmp (line, "LeadSuit: ", 10) == 0)
        {
          /* Reconstruct the leader from the already-parsed CurrentTrick cards
           * and the stored current_player. The leader is the player who played
           * the first card in the trick, i.e. the earliest player (going
           * clockwise from the player who still hasn't played yet, going
           * backwards). We stored it in cards[] above; find the first non-null
           * card starting from (current_player+1) % 4. */
          for (int i = 1; i <= 4; i++)
            {
              direction_t cand
                  = (direction_t)((state->current_player + i) % 4);
              if (state->current_trick.cards[cand].id != -1)
                {
                  state->current_trick.leader = cand;
                  break;
                }
            }
        }
      return true;
    default:
      fprintf (stderr,
               "Line %d: Unrecognized extra line in game section -> '%s'\n",
               line_num, line);
      return false;
    }
}

/* ============================================================================
 * Public API: load_from_file
 * ============================================================================
 */

/**
 * @brief Load a game state from a file.
 */
bool
load_from_file (game_t *state, const char *filename)
{
  if (!state || !filename)
    return false;

  FILE *f = fopen (filename, "r");
  if (!f)
    {
      fprintf (stderr, "Error: Cannot open file '%s'\n", filename);
      return false;
    }

  /* Temporary state to ensure atomic update */
  game_t tmp_state;
  game_init (&tmp_state);

  parse_context_t ctx = { .line_num = 0,
                          .in_block_comment = false,
                          .current_section = SECTION_NONE };

  parse_game_ctx_t game_ctx = { .state = GAME_STATE_EXPECT_CURRENT_PLAYER,
                                .hands_parsed = 0,
                                .current_hand_dir = NORTH,
                                .seen_cards = 0ULL };

  char line[256];

  bool success = true;
  bool seen_settings = false;
  bool seen_game = false;

  while (fgets (line, sizeof (line), f))
    {
      ctx.line_num++;

      if (!sanitize_line (line, &ctx))
        continue; /* Skip empty or fully commented lines */

      /* Section transition */
      if (line[0] == '[')
        {
          if (strcmp (line, "[settings]") == 0)
            {
              ctx.current_section = SECTION_SETTINGS;
              seen_settings = true;
            }
          else if (strcmp (line, "[game]") == 0)
            {
              ctx.current_section = SECTION_GAME;
              seen_game = true;
            }
          else if (strcmp (line, "[history]") == 0)
            {
              ctx.current_section = SECTION_HISTORY;
            }
          else
            {
              fprintf (stderr, "Line %d: Unknown section '%s'\n", ctx.line_num,
                       line);
              success = false;
              break;
            }
          continue;
        }

      /* Route to specific section parser based on state */
      if (ctx.current_section == SECTION_SETTINGS)
        {
          if (!parse_settings_line (&tmp_state, line, ctx.line_num))
            success = false;
        }
      else if (ctx.current_section == SECTION_GAME)
        {
          if (!parse_game_line (&tmp_state, line, &game_ctx, ctx.line_num))
            success = false;
        }
      else if (ctx.current_section == SECTION_HISTORY)
        {
          if (strncmp (line, "Trick ", 6) == 0)
            {
              /* On first trick line, reset tricks_won counters since we'll
               * recompute them from the history. The Tricks-NS/EW values
               * were only for consistency checking. */
              if (tmp_state.played_trick_count == 0)
                {
                  for (int i = 0; i < 4; i++)
                    tmp_state.player_list[i].tricks_won = 0;
                }

              const char *p = strchr (line, ':');
              if (p)
                {
                  p++;
                  int t_idx = tmp_state.played_trick_count;
                  if (t_idx < 13)
                    {
                      played_trick_t *pt = &tmp_state.played_tricks[t_idx];

                      char buf[256];
                      strncpy (buf, p, sizeof (buf) - 1);
                      buf[sizeof (buf) - 1] = '\0';

                      char *token = strtok (buf, " ");
                      bool first_token = true;

                      while (token)
                        {
                          direction_t d;
                          card_t c;
                          /* Pass NULL for mask because these cards are already
                           * marked 'seen' in the hands. */
                          if (parse_compact_card_token (token, &d, &c, NULL))
                            {
                              if (first_token)
                                {
                                  pt->leader = d;
                                  first_token = false;
                                }
                              pt->cards[d] = c;
                              /* Remove this card from player's hand since it
                               * has been played! */
                              hand_remove_card (&tmp_state.player_list[d].hand,
                                                c);
                            }
                          token = strtok (NULL, " ");
                        }

                      /* Determine winner of that trick */
                      if (!first_token)
                        {
                          direction_t winner = pt->leader;
                          card_t winning_card = pt->cards[winner];
                          for (int i = 1; i < 4; i++)
                            {
                              direction_t d
                                  = (direction_t)((pt->leader + i) % 4);
                              if (pt->cards[d].id != -1)
                                {
                                  if (!card_best (winning_card, pt->cards[d],
                                                  tmp_state.trump))
                                    {
                                      winning_card = pt->cards[d];
                                      winner = d;
                                    }
                                }
                            }
                          pt->winner = winner;
                          /* Update individual player's tricks_won count */
                          tmp_state.player_list[winner].tricks_won++;
                          tmp_state.played_trick_count++;
                        }
                    }
                }
            }
        }
    }

  fclose (f);

  if (success)
    {
      /* If no current trick is in progress but we're in play or finished
       * phase, set current_trick.leader to current_player (who would lead
       * next). */
      bool has_current_trick = false;
      for (int i = 0; i < 4; i++)
        if (tmp_state.current_trick.cards[i].id != -1)
          has_current_trick = true;
      if (!has_current_trick
          && (tmp_state.phase == PHASE_PLAY
              || tmp_state.phase == PHASE_FINISHED))
        tmp_state.current_trick.leader = tmp_state.current_player;

      if (!seen_settings || !seen_game)
        {
          fprintf (stderr, "Error: Missing required [settings] or [game] "
                           "section in file.\n");
          success = false;
        }
      else
        {
          /* Validate that the FSM reached a terminal state consistent with
           * the declared phase.  EXPECT_CONTRACT is valid only for
           * PHASE_BIDDING (auction still open, no contract lines).
           * EXPECT_OPTIONAL is valid for PHASE_PLAY / PHASE_FINISHED.
           * Any other state (e.g. EXPECT_DOUBLED, EXPECT_TRICKS_*) means
           * the file is truncated. */
          bool valid_terminal = false;
          if (game_ctx.state == GAME_STATE_EXPECT_OPTIONAL)
            valid_terminal = true;
          else if (game_ctx.state == GAME_STATE_EXPECT_CONTRACT
                   && tmp_state.phase == PHASE_BIDDING)
            valid_terminal = true;

          if (!valid_terminal)
            {
              fprintf (stderr,
                       "Error: Incomplete [game] section (parser state %d, "
                       "phase %d). Unexpected EOF or missing lines.\n",
                       game_ctx.state, tmp_state.phase);
              success = false;
            }

          /* Final Consistency Checks (F21) */
          if (success)
            {
              /* 1. All 52 cards must be present if game has started or
               * finished */
              if (game_ctx.seen_cards != 0xFFFFFFFFFFFFFULL)
                {
                  fprintf (stderr,
                           "Error: Missing cards in save file (only %d "
                           "bits set). All 52 cards are required.\n",
                           __builtin_popcountll (game_ctx.seen_cards));
                  success = false;
                }

              /* 2. Each player must have exactly 13 cards (hand + played) */
              for (int i = 0; i < 4; i++)
                {
                  int in_hand = hand_count (&tmp_state.player_list[i].hand);
                  int won = 0;
                  /* This covers tricks in history */
                  for (int t = 0; t < tmp_state.played_trick_count; t++)
                    {
                      if (tmp_state.played_tricks[t].cards[i].id != -1)
                        won++;
                    }
                  /* This covers current trick in progress */
                  if (tmp_state.current_trick.cards[i].id != -1)
                    won++;

                  if (in_hand + won != 13)
                    {
                      fprintf (stderr,
                               "Error: Player %s has %d cards total "
                               "(expected 13).\n",
                               dir_to_str ((direction_t)i), in_hand + won);
                      success = false;
                    }
                }

              /* 3. Trick counts must be consistent */
              int ns_won = tmp_state.player_list[NORTH].tricks_won
                           + tmp_state.player_list[SOUTH].tricks_won;
              int ew_won = tmp_state.player_list[EAST].tricks_won
                           + tmp_state.player_list[WEST].tricks_won;
              if (ns_won + ew_won != tmp_state.played_trick_count)
                {
                  fprintf (stderr,
                           "Error: Trick count mismatch (NS:%d + EW:%d "
                           "!= history:%d).\n",
                           ns_won, ew_won, tmp_state.played_trick_count);
                  success = false;
                }
            }
        }
    }

  if (success)
    {
      /* 4. Transactional commit: clear existing state's history before swap
       * to prevent memory leaks from the previous session. */
      game_clear_history (state);
      *state = tmp_state; /* Atomic swap */
      return true;
    }

  return false;
}

/* ============================================================================
 * History Replay Helpers (moved from game.c)
 * ============================================================================
 */

static bool
parse_internal_bid (const char *token, bid_t *b)
{
  if (strcmp (token, "P") == 0)
    {
      b->type = BID_PASS;
      return true;
    }
  if (strcmp (token, "X") == 0)
    {
      b->type = BID_DOUBLE;
      return true;
    }
  if (strcmp (token, "XX") == 0)
    {
      b->type = BID_REDOUBLE;
      return true;
    }

  /* Must be a call like "1H" or "7NT" */
  b->type = BID_CALL;
  b->level = token[0] - '0';
  if (b->level < 1 || b->level > 7)
    return false;

  const char *suit_part = token + 1;
  if (strcmp (suit_part, "C") == 0)
    b->strain = CLUB;
  else if (strcmp (suit_part, "D") == 0)
    b->strain = DIAMOND;
  else if (strcmp (suit_part, "H") == 0)
    b->strain = HEART;
  else if (strcmp (suit_part, "S") == 0)
    b->strain = SPADE;
  else if (strcmp (suit_part, "NT") == 0)
    b->strain = NO_TRUMP;
  else
    return false;

  return true;
}

static bool
parse_internal_play (const char *token, direction_t *dir, card_t *card)
{
  /* Expected format "N:HA" or "W:10S" */
  if (strlen (token) < 4 || token[1] != ':')
    return false;

  char d_char = (char)toupper (token[0]);
  if (d_char == 'N')
    *dir = NORTH;
  else if (d_char == 'E')
    *dir = EAST;
  else if (d_char == 'S')
    *dir = SOUTH;
  else if (d_char == 'W')
    *dir = WEST;
  else
    return false;

  const char *inner = token + 2;
  size_t inner_len = strlen (inner);
  if (inner_len < 2)
    return false;

  char suit_char = (char)toupper (inner[inner_len - 1]);
  if (suit_char == 'H')
    card->color = HEART;
  else if (suit_char == 'D')
    card->color = DIAMOND;
  else if (suit_char == 'C')
    card->color = CLUB;
  else if (suit_char == 'S')
    card->color = SPADE;
  else
    return false;

  /* Value is everything between ':' and suit char */
  char val_buf[4] = { 0 };
  strncpy (val_buf, inner, inner_len - 1);
  if (strcmp (val_buf, "A") == 0)
    card->value = ACE;
  else if (strcmp (val_buf, "K") == 0)
    card->value = KING;
  else if (strcmp (val_buf, "Q") == 0)
    card->value = QUEEN;
  else if (strcmp (val_buf, "J") == 0)
    card->value = JACK;
  else
    {
      int v = atoi (val_buf);
      if (v < 2 || v > 10)
        return false;
      card->value = (value_t)v;
    }

  /* Compute unique card ID (same formula as card_create) */
  card->id = card->color * 13 + (card->value - 2);

  return true;
}

bool
save_play_history (game_t *state, const char *history_str)
{
  if (!state || !history_str)
    return false;

  char *buf = strdup (history_str);
  if (!buf)
    return false;

  bool ok = true;
  char *token = strtok (buf, " ");
  while (token)
    {
      if (strlen (token) == 0)
        {
          token = strtok (NULL, " ");
          continue;
        }

      if (strchr (token, ':'))
        {
          /* Play token */
          direction_t d;
          card_t c;
          if (parse_internal_play (token, &d, &c))
            {
              if (!game_play_card (state, d, c))
                {
                  ok = false;
                  break;
                }
            }
          else
            {
              ok = false;
              break;
            }
        }
      else
        {
          /* Bid token */
          bid_t b;
          if (parse_internal_bid (token, &b))
            {
              if (!game_add_bid (state, b))
                {
                  ok = false;
                  break;
                }
            }
          else
            {
              ok = false;
              break;
            }
        }
      token = strtok (NULL, " ");
    }

  free (buf);
  return ok;
}
