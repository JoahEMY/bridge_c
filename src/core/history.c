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
#include "core/game.h"
#include "core/card.h"
#include <stdio.h>
#include <stdbool.h>

/* =========================================================================
 * Local helpers (used once write_ stubs are implemented)
 * ========================================================================= */

/** Value → short string: "A","K","Q","J","10","9",...,"2" */
__attribute__((unused)) static const char *
val_str (value_t v)
{
  switch (v)
    {
    case ACE:   return "A";  case KING:  return "K";
    case QUEEN: return "Q";  case JACK:  return "J";
    case TEN:   return "10"; case NINE:  return "9";
    case EIGHT: return "8";  case SEVEN: return "7";
    case SIX:   return "6";  case FIVE:  return "5";
    case FOUR:  return "4";  case THREE: return "3";
    case TWO:   return "2";  default:    return "?";
    }
}

/** Color → single char: 'S','H','D','C' */
__attribute__((unused)) static char
color_char (color_t c)
{
  switch (c)
    {
    case SPADE:   return 'S';  case HEART:   return 'H';
    case DIAMOND: return 'D';  case CLUB:    return 'C';
    default:      return '?';
    }
}

/** Vulnerability → "None Vuln" / "NS Vuln" / "EW Vuln" / "All Vuln" */
__attribute__((unused)) static const char *
vuln_str (vulnerability_t v)
{
  switch (v)
    {
    case VULN_NS:  return "NS Vuln";  case VULN_EW: return "EW Vuln";
    case VULN_ALL: return "All Vuln"; default:      return "None Vuln";
    }
}

/** Trump color → "NT","S","H","D","C" */
__attribute__((unused)) static const char *
trump_str (color_t trump)
{
  switch (trump)
    {
    case SPADE:   return "S";  case HEART:   return "H";
    case DIAMOND: return "D";  case CLUB:    return "C";
    default:      return "NT";
    }
}

/** Direction → first letter: 'N','E','S','W' */
__attribute__((unused)) static char
dir_char (direction_t d)
{
  switch (d)
    {
    case NORTH: return 'N';  case EAST: return 'E';
    case SOUTH: return 'S';  case WEST: return 'W';
    default:    return '?';
    }
}

/** Direction → full name */
__attribute__((unused)) static const char *
dir_name (direction_t d)
{
  switch (d)
    {
    case NORTH: return "North";  case EAST: return "East";
    case SOUTH: return "South";  case WEST: return "West";
    default:    return "?";
    }
}

/** Build a compact card string "ValeurCouleur" (e.g. "AS", "10H"). */
__attribute__((unused)) static char *
card_compact (card_t card, char buf[4])
{
  if (card.id < 0) { buf[0] = '?'; buf[1] = '\0'; return buf; }
  snprintf (buf, 4, "%s%c", val_str (card.value), color_char (card.color));
  return buf;
}

/* =========================================================================
 * Forward declarations (implemented in later commits)
 * ========================================================================= */

static void write_header        (FILE *f, const game_t *state, int deal_num);
static void write_initial_hands (FILE *f, const game_t *state);
static void write_bidding       (FILE *f, const game_t *state);
static void write_play          (FILE *f, const game_t *state);
static void write_final_score   (FILE *f, const game_t *state);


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
  write_header (f, state, deal_num);
  write_initial_hands (f, state);
  write_bidding (f, state);
  write_play (f, state);
  if (state->phase == PHASE_FINISHED)
    write_final_score (f, state);
}

/* =========================================================================
 * Stubs 
 * ========================================================================= */

static void
write_header (FILE *f, const game_t *state, int deal_num)
{
  /* TODO: F25 — contract header line */
  (void)f; (void)state; (void)deal_num;
}

static void
write_initial_hands (FILE *f, const game_t *state)
{
  /* TODO: F25 — Vulnerability, Dealer, and 4 × hand snapshot */
  (void)f; (void)state;
}

static void
write_bidding (FILE *f, const game_t *state)
{
  /* TODO: F25 — bidding sequence (North: 1H; East: Pass; ...) */
  (void)f; (void)state;
}

static void
write_play (FILE *f, const game_t *state)
{
  /* TODO: F25 — Lead: N:KS + Trick N: N:KS E:2S S:3S W:4S */
  (void)f; (void)state;
}

static void
write_final_score (FILE *f, const game_t *state)
{
  /* TODO: F25 — Final score: North/South=X East/West=Y */
  (void)f; (void)state;
}
