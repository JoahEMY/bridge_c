/**
 * @file bid_eval.c
 * @brief Hand evaluation and auction inference for the AI bidding module.
 *
 * Improvements over v1:
 *  - bid_eval_get_role()  : determines the player's role in the auction
 *                           (opener, responder, overcaller, advancer).
 *  - bid_eval_infer()     : context-aware inference that reads ALL bids in
 *                           the history, not just the target player's bids.
 *                           Interprets responses differently from openings,
 *                           and takeout doubles correctly.
 *  - bid_eval_hand()      : unchanged (still correct).
 *  - bid_eval_suit_hcp()  : unchanged.
 *  - bid_eval_has_stopper(): unchanged.
 *  - bid_eval_expected_score(): unchanged.
 */

#include "ai/bid_eval.h"
#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/** Return the partner of a given direction. */
static direction_t
get_partner_of (direction_t d)
{
  /* NORTH(0)<->SOUTH(2),  EAST(1)<->WEST(3) */
  return (direction_t)((d + 2) % 4);
}

/** Return true if two players are on the same team. */
static bool
same_team (direction_t a, direction_t b)
{
  return ((int)a % 2) == ((int)b % 2);
}

/**
 * Find the index of the first BID_CALL in the history (-1 if none).
 * Used to distinguish the opening bid from responses.
 */
static int
first_call_index (const bid_t *history, int count)
{
  for (int i = 0; i < count; i++)
    if (history[i].type == BID_CALL)
      return i;
  return -1;
}

/**
 * Find the index of the first BID_CALL made by `team` (0=NS, 1=EW).
 * Returns -1 if none.
 */
static int
first_call_by_team (const bid_t *history, int count, int team)
{
  for (int i = 0; i < count; i++)
    if (history[i].type == BID_CALL && (int)history[i].bidder % 2 == team)
      return i;
  return -1;
}

/* ------------------------------------------------------------------ */
/*  HCP and stopper helpers                                             */
/* ------------------------------------------------------------------ */

int
bid_eval_suit_hcp (const suit_bitboard_t suits[4], color_t suit)
{
  suit_bitboard_t hand = suits[suit];
  int hcp = 0;

  /* Bit positions: ACE=12, KING=11, QUEEN=10, JACK=9 (value - 2) */
  if (hand & (1u << (ACE - 2)))
    hcp += 4;
  if (hand & (1u << (KING - 2)))
    hcp += 3;
  if (hand & (1u << (QUEEN - 2)))
    hcp += 2;
  if (hand & (1u << (JACK - 2)))
    hcp += 1;

  return hcp;
}

bool
bid_eval_has_stopper (const suit_bitboard_t suits[4], color_t suit, int length)
{
  suit_bitboard_t hand = suits[suit];

  if (hand & (1u << (ACE - 2)))
    return true;
  if ((hand & (1u << (KING - 2))) && length >= 2)
    return true;
  if ((hand & (1u << (QUEEN - 2))) && length >= 3)
    return true;
  if ((hand & (1u << (JACK - 2))) && length >= 4)
    return true;

  return false;
}

/* ------------------------------------------------------------------ */
/*  Hand evaluation                                                     */
/* ------------------------------------------------------------------ */

hand_eval_t
bid_eval_hand (const game_t *state, direction_t player)
{
  hand_eval_t eval;
  const suit_bitboard_t *suits = state->player_list[player].hand.suits;

  memset (&eval, 0, sizeof (eval));

  /* HCP and length per suit */
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      eval.hcp += bid_eval_suit_hcp (suits, (color_t)suit);
      eval.length[suit]
          = hand_count_suit (&state->player_list[player].hand, (color_t)suit);
    }

  /* Distribution points: void=3, singleton=2, doubleton=1 */
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (eval.length[suit] == 0)
        eval.dist_pts += 3;
      else if (eval.length[suit] == 1)
        eval.dist_pts += 2;
      else if (eval.length[suit] == 2)
        eval.dist_pts += 1;
    }

  eval.total_pts = eval.hcp + eval.dist_pts;

  /* Longest suit (SPADE preferred on ties) */
  eval.longest_suit = SPADE;
  eval.longest_length = eval.length[SPADE];
  for (int suit = HEART; suit >= CLUB; suit--)
    {
      if (eval.length[suit] > eval.longest_length)
        {
          eval.longest_length = eval.length[suit];
          eval.longest_suit = suit;
        }
    }

  /* Balanced hand: 4-3-3-3, 4-4-3-2, 5-3-3-2 */
  int voids = 0, singletons = 0, doubletons = 0, fives = 0;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      if (eval.length[suit] == 0)
        voids++;
      else if (eval.length[suit] == 1)
        singletons++;
      else if (eval.length[suit] == 2)
        doubletons++;
      else if (eval.length[suit] >= 5)
        fives++;
    }
  eval.balanced
      = (voids == 0 && singletons == 0 && doubletons <= 1 && fives <= 1);

  /* Stoppers */
  for (int suit = CLUB; suit <= SPADE; suit++)
    eval.has_stopper[suit]
        = bid_eval_has_stopper (suits, (color_t)suit, eval.length[suit]);

  return eval;
}

/* ------------------------------------------------------------------ */
/*  Role determination                                                  */
/* ------------------------------------------------------------------ */

/**
 * bid_eval_get_role - Determine the role of `player` in the auction.
 *
 * Rules:
 *  OPENER     : `player` made the very first BID_CALL of the auction.
 *  RESPONDER  : `player`'s partner was the opener (first call on their team).
 *  OVERCALLER : `player` was the first on their team to bid a BID_CALL,
 *               but the opposing team had already opened.
 *  ADVANCER   : `player`'s partner is the overcaller.
 *
 * Returns ROLE_OPENER as a safe default when no call has been made yet.
 */
bid_role_t
bid_eval_get_role (const bid_t *history, int count, direction_t player)
{
  int player_team = (int)player % 2;
  int opponent_team = 1 - player_team;

  int first_call_ever = first_call_index (history, count);
  int first_call_player_team
      = first_call_by_team (history, count, player_team);
  int first_call_opp_team = first_call_by_team (history, count, opponent_team);

  if (first_call_ever < 0)
    return ROLE_OPENER; /* auction not started */

  /* Is `player` the one who made the first call on their team? */
  bool player_is_first_caller
      = (first_call_player_team >= 0
         && history[first_call_player_team].bidder == player);

  if (player_is_first_caller)
    {
      /* Did opponents open before us? */
      if (first_call_opp_team >= 0
          && first_call_opp_team < first_call_player_team)
        return ROLE_OVERCALLER;
      return ROLE_OPENER;
    }
  else
    {
      /* `player` is the partner of the first caller on their team. */
      direction_t partner = get_partner_of (player);
      bool partner_is_first_caller
          = (first_call_player_team >= 0
             && history[first_call_player_team].bidder == partner);

      if (partner_is_first_caller)
        {
          if (first_call_opp_team >= 0
              && first_call_opp_team < first_call_player_team)
            return ROLE_ADVANCER;
          return ROLE_RESPONDER;
        }
    }

  return ROLE_OPENER; /* fallback */
}

/* ------------------------------------------------------------------ */
/*  Context-aware auction inference                                     */
/* ------------------------------------------------------------------ */

/**
 * bid_eval_infer - Build a bid_inference_t for `player` by reading the
 * complete bid history.
 *
 * Key improvements vs v1:
 *  1. Reads ALL bids (not just `player`'s) to track:
 *     - partner_anchor  : partner's first named suit / NT context.
 *     - opp_anchor      : main opponent's suit (for overcall interpretation).
 *  2. Interprets `player`'s bids relative to their role:
 *     - OPENER/OVERCALLER : independent opening strength rules.
 *     - RESPONDER/ADVANCER: responsive rules (lower HCP thresholds,
 *                           suit-support counts, etc.).
 *  3. Takeout doubles are interpreted correctly (support in other suits).
 */
bid_inference_t
bid_eval_infer (const game_t *state, direction_t player)
{
  bid_inference_t inf;
  memset (&inf, 0, sizeof (inf));

  /* Wide-open initial ranges */
  inf.min_hcp = 0;
  inf.max_hcp = 37;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      inf.min_length[suit] = 0;
      inf.max_length[suit] = 13;
    }

  direction_t partner = get_partner_of (player);

  /* ----------------------------------------------------------------
   * Pass 1: scan the whole history to build context arrays.
   *
   * partner_anchor_suit   : suit named first by partner (-1 = none).
   * partner_anchor_level  : level of that first call.
   * partner_nt_level      : level of partner's first NT call (0 = none).
   * opp_anchor_suit       : suit named by the main opponent (the one
   *                         who bid before player's team if any).
   * partner_has_bid       : partner made at least one BID_CALL.
   * ---------------------------------------------------------------- */
  int partner_anchor_suit = -1;
  int partner_anchor_level = 0;
  int partner_nt_level = 0;
  int opp_anchor_suit = -1;
  bool partner_has_bid = false;

  for (int i = 0; i < state->bid_count; i++)
    {
      bid_t b = state->bids[i];
      direction_t bidder = b.bidder;

      if (b.type != BID_CALL)
        continue;

      if (bidder == partner)
        {
          partner_has_bid = true;
          if (b.strain == NO_TRUMP && partner_nt_level == 0)
            partner_nt_level = b.level;
          else if (b.strain != NO_TRUMP && partner_anchor_suit < 0)
            {
              partner_anchor_suit = (int)b.strain;
              partner_anchor_level = b.level;
            }
        }
      else if (!same_team (bidder, player) && opp_anchor_suit < 0
               && b.strain != NO_TRUMP)
        {
          opp_anchor_suit = (int)b.strain;
        }
    }

  /* ----------------------------------------------------------------
   * Pass 2: scan only `player`'s bids and interpret them in context.
   * ---------------------------------------------------------------- */
  bid_role_t role = bid_eval_get_role (state->bids, state->bid_count, player);
  inf.role = role;
  bool first_own_bid = true; /* true until we see player's first action */

  for (int i = 0; i < state->bid_count; i++)
    {
      if (state->bids[i].bidder != player)
        continue;

      bid_t b = state->bids[i];

      /* ---- PASS -------------------------------------------------- */
      if (b.type == BID_PASS)
        {
          if (first_own_bid)
            {
              /* Opening pass = sub-opening values */
              if (inf.max_hcp > 12)
                inf.max_hcp = 12;
            }
          first_own_bid = false;
          continue;
        }

      /* ---- DOUBLE ------------------------------------------------- */
      if (b.type == BID_DOUBLE)
        {
          first_own_bid = false;

          if (first_own_bid || role == ROLE_OPENER || role == ROLE_OVERCALLER)
            {
              /*
               * Takeout double: opening-strength hand with support in
               * the three suits other than the opponent's anchor.
               */
              if (inf.min_hcp < 12)
                inf.min_hcp = 12;

              /* Support (3+ cards) in every suit except the doubled one */
              for (int s = CLUB; s <= SPADE; s++)
                {
                  if (s == opp_anchor_suit)
                    continue; /* no length requirement in opponent's suit */
                  if (inf.min_length[s] < 3)
                    inf.min_length[s] = 3;
                }
            }
          else
            {
              /*
               * Penalty / cooperative double (partner has bid):
               * implies points, not shape.
               */
              if (inf.min_hcp < 10)
                inf.min_hcp = 10;
            }
          continue;
        }

      /* ---- REDOUBLE ----------------------------------------------- */
      if (b.type == BID_REDOUBLE)
        {
          first_own_bid = false;
          /* Redouble = strong hand, 10+ HCP */
          if (inf.min_hcp < 10)
            inf.min_hcp = 10;
          continue;
        }

      /* ---- BID_CALL ----------------------------------------------- */
      if (b.type != BID_CALL)
        {
          first_own_bid = false;
          continue;
        }

      bool is_response = partner_has_bid
                         && (role == ROLE_RESPONDER || role == ROLE_ADVANCER);

      /* ==============================================================
       * NT bids
       * ============================================================== */
      if (b.strain == NO_TRUMP)
        {
          inf.likely_balanced = true;
          for (int suit = CLUB; suit <= SPADE; suit++)
            if (inf.max_length[suit] > 5)
              inf.max_length[suit] = 5;

          if (!is_response)
            {
              /* Opening / rebid NT ranges */
              if (b.level == 1)
                {
                  inf.min_hcp = 15;
                  inf.max_hcp = 17;
                }
              if (b.level == 2)
                {
                  inf.min_hcp = 20;
                  inf.max_hcp = 21;
                }
              if (b.level == 3)
                {
                  inf.min_hcp = 25;
                  inf.max_hcp = 27;
                }
            }
          else
            {
              /*
               * NT response to partner's opening:
               *  1NT = 6-10 (no fit, no 4-card major)
               *  2NT = 11-12 (invitational)
               *  3NT = 13-15 (game values)
               */
              if (b.level == 1)
                {
                  inf.min_hcp = 6;
                  inf.max_hcp = 10;
                }
              if (b.level == 2)
                {
                  inf.min_hcp = 11;
                  inf.max_hcp = 12;
                }
              if (b.level == 3)
                {
                  inf.min_hcp = 13;
                  inf.max_hcp = 15;
                }
            }

          first_own_bid = false;
          continue;
        }

      /* ==============================================================
       * Suit bids
       * ============================================================== */
      color_t suit = b.strain;

      if (!is_response)
        {
          /* --------------------------------------------------------
           * Independent opening / overcall interpretation
           * (same logic as v1, enriched for overcalls)
           * -------------------------------------------------------- */
          switch (b.level)
            {
            case 1:
              if (inf.min_hcp < 12)
                inf.min_hcp = 12;
              if (inf.min_length[suit] < 4)
                inf.min_length[suit] = 4;
              break;
            case 2:
              if (opp_anchor_suit >= 0)
                {
                  /* 2-level overcall: good suit, decent hand */
                  if (inf.min_hcp < 10)
                    inf.min_hcp = 10;
                  if (inf.min_length[suit] < 5)
                    inf.min_length[suit] = 5;
                }
              else
                {
                  /* Natural 2-level opening (weak two or strong) */
                  if (inf.min_hcp < 10)
                    inf.min_hcp = 10;
                  if (inf.min_length[suit] < 6)
                    inf.min_length[suit] = 6;
                }
              break;
            case 3:
              /* Preemptive: long suit, weak hand */
              if (inf.min_hcp < 6)
                inf.min_hcp = 6;
              if (inf.max_hcp > 11)
                inf.max_hcp = 11;
              if (inf.min_length[suit] < 7)
                inf.min_length[suit] = 7;
              break;
            default:
              /* 4+ level opening: very strong or sacrifice */
              if (inf.min_hcp < 16)
                inf.min_hcp = 16;
              if (inf.min_length[suit] < 5)
                inf.min_length[suit] = 5;
              break;
            }
        }
      else
        {
          /* --------------------------------------------------------
           * Response / advance interpretation
           * -------------------------------------------------------- */

          bool is_support
              = (partner_anchor_suit >= 0 && (int)suit == partner_anchor_suit);
          bool is_new_suit = !is_support && b.strain != NO_TRUMP;

          if (is_support)
            {
              /*
               * Raising partner's suit:
               *  2-level raise = 6-9 HCP, 3+ cards
               *  3-level raise = 10-12 HCP, 4+ cards (invitational)
               *  4-level raise = 0-9 or 13+ HCP (pre-emptive or game)
               */
              if (b.level == partner_anchor_level + 1)
                {
                  if (inf.min_hcp < 6)
                    inf.min_hcp = 6;
                  if (inf.max_hcp > 9)
                    inf.max_hcp = 9;
                  if (inf.min_length[suit] < 3)
                    inf.min_length[suit] = 3;
                }
              else if (b.level == partner_anchor_level + 2)
                {
                  if (inf.min_hcp < 10)
                    inf.min_hcp = 10;
                  if (inf.max_hcp > 12)
                    inf.max_hcp = 12;
                  if (inf.min_length[suit] < 4)
                    inf.min_length[suit] = 4;
                }
              else if (b.level >= partner_anchor_level + 3)
                {
                  /* Game raise: either pre-emptive (0-9) or strong (13+).
                   * We can't disambiguate without more context here. */
                  if (inf.min_length[suit] < 4)
                    inf.min_length[suit] = 4;
                }
            }
          else if (is_new_suit)
            {
              /*
               * New suit response = forcing; shows 4+ cards in the suit.
               *  1-level = 6+ HCP
               *  2-level = 10+ HCP (reverse / new suit at 2)
               */
              if (b.level == 1)
                {
                  if (inf.min_hcp < 6)
                    inf.min_hcp = 6;
                  if (inf.min_length[suit] < 4)
                    inf.min_length[suit] = 4;
                }
              else if (b.level == 2)
                {
                  if (inf.min_hcp < 10)
                    inf.min_hcp = 10;
                  if (inf.min_length[suit] < 4)
                    inf.min_length[suit] = 4;
                }
              else
                {
                  /* Jump shift = 16+ HCP, strong suit */
                  if (inf.min_hcp < 16)
                    inf.min_hcp = 16;
                  if (inf.min_length[suit] < 5)
                    inf.min_length[suit] = 5;
                }
            }
        }

      first_own_bid = false;
    }

  return inf;
}

/* ------------------------------------------------------------------ */
/*  Expected score helper                                               */
/* ------------------------------------------------------------------ */

int
bid_eval_expected_score (const game_t *state, int level, color_t strain,
                         int tricks)
{
  game_t tmp = *state;
  tmp.contract_level = level;
  tmp.trump = strain;

  direction_t partner = get_partner_of (tmp.declarer);
  tmp.player_list[tmp.declarer].tricks_won = tricks;
  tmp.player_list[partner].tricks_won = 0;

  return game_get_declarer_score (&tmp);
}
