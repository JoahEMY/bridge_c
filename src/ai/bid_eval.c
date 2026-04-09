/**
 * @file bid_eval.c
 * @brief Hand evaluation and auction inference for the AI bidding module.
 */

#include "ai/bid_eval.h"
#include "core/card.h"
#include "core/game.h"
#include "core/type.h"
#include <string.h>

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

  /* Ace alone = stopper */
  if (hand & (1u << (ACE - 2)))
    return true;

  /* Kx = King + at least one other card */
  if ((hand & (1u << (KING - 2))) && length >= 2)
    return true;

  /* Qxx = Queen + at least two other cards */
  if ((hand & (1u << (QUEEN - 2))) && length >= 3)
    return true;

  /* Jxxx = Jack + at least three other cards */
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
  eval.hcp = 0;
  for (int suit = CLUB; suit <= SPADE; suit++)
    {
      eval.hcp += bid_eval_suit_hcp (suits, (color_t)suit);
      eval.length[suit]
          = hand_count_suit (&state->player_list[player].hand, (color_t)suit);
    }

  /* Distribution points */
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

  /* Longest suit (SPADE preferred on ties — highest rank) */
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
/*  Auction inference                                                   */
/* ------------------------------------------------------------------ */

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

  bool first_bid = true;

  for (int i = 0; i < state->bid_count; i++)
    {
      if (state->bids[i].bidder != player)
        continue;

      bid_t b = state->bids[i];

      if (b.type == BID_PASS && first_bid)
        {
          /* Opening pass: less than opening values */
          if (inf.max_hcp > 12)
            inf.max_hcp = 12;
          first_bid = false;
          continue;
        }

      if (b.type == BID_DOUBLE)
        {
          if (inf.min_hcp < 12)
            inf.min_hcp = 12;
          first_bid = false;
          continue;
        }

      if (b.type != BID_CALL)
        continue;

      first_bid = false;

      /* NT bids: balanced hand */
      if (b.strain == NO_TRUMP)
        {
          inf.likely_balanced = true;
          for (int suit = CLUB; suit <= SPADE; suit++)
            if (inf.max_length[suit] > 5)
              inf.max_length[suit] = 5;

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
          continue;
        }

      /* Suit bids */
      color_t suit = b.strain;
      switch (b.level)
        {
        case 1:
          if (inf.min_hcp < 12)
            inf.min_hcp = 12;
          if (inf.min_length[suit] < 4)
            inf.min_length[suit] = 4;
          break;
        case 2:
          if (inf.min_hcp < 10)
            inf.min_hcp = 10;
          if (inf.min_length[suit] < 6)
            inf.min_length[suit] = 6;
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
          if (inf.min_hcp < 16)
            inf.min_hcp = 16;
          if (inf.min_length[suit] < 5)
            inf.min_length[suit] = 5;
          break;
        }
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
  /* Build a temporary game state with the hypothetical contract */
  game_t tmp = *state;
  tmp.contract_level = level;
  tmp.trump = strain;

  /* Assign all tricks to declarer for the projection */
  direction_t partner = get_partner (tmp.declarer);
  tmp.player_list[tmp.declarer].tricks_won = tricks;
  tmp.player_list[partner].tricks_won = 0;

  return game_get_declarer_score (&tmp);
}
