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
#include <stdio.h>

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
 * Stubs — to be implemented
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
