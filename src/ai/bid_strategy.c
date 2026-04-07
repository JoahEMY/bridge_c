/**
 * @file bid_strategy.c
 * @brief Per-personality bidding strategies for the AI (F37).
 */

#include "ai/bid_strategy.h"
#include "ai/auction.h"
#include "core/bidding.h"
#include "core/game.h"
#include "core/type.h"

/* ------------------------------------------------------------------ */
/*  Shared helpers                                                      */
/* ------------------------------------------------------------------ */

bid_t
bid_strategy_find (const game_t *state, int level, color_t strain)
{
  bid_t candidate;
  candidate.bidder = state->current_player;
  candidate.type = BID_CALL;
  candidate.level = level;
  candidate.strain = strain;

  if (bidding_is_valid (state->bids, state->bid_count, candidate))
    return candidate;

  /* Fallback: pass */
  bid_t pass = { state->current_player, BID_PASS, 0, CLUB };
  return pass;
}

bid_t
bid_strategy_lowest_legal (const game_t *state)
{
  bid_t candidate;
  candidate.bidder = state->current_player;
  candidate.type = BID_CALL;

  for (int level = 1; level <= 7; level++)
    for (int suit = CLUB; suit <= NO_TRUMP; suit++)
      {
        candidate.level = level;
        candidate.strain = (color_t)suit;
        if (bidding_is_valid (state->bids, state->bid_count, candidate))
          return candidate;
      }

  bid_t pass = { state->current_player, BID_PASS, 0, CLUB };
  return pass;
}

/* ------------------------------------------------------------------ */
/*  Opportunist strategy                                                */
/* ------------------------------------------------------------------ */

bid_t
bid_strategy_opportunist (const game_t *state, const hand_eval_t *eval,
                          const int scores[4])
{
  (void)scores;
  direction_t player = state->current_player;
  bool vul = auction_is_vulnerable (state, player);

  /* Slam exploration: 19+ points */
  if (eval->total_pts >= 19 && eval->longest_length >= 5)
    {
      bid_t slam = bid_strategy_find (state, 6, (color_t)eval->longest_suit);
      if (slam.type == BID_CALL)
        return slam;
    }

  /* Game in NT: balanced 15+ */
  if (eval->total_pts >= 15 && eval->balanced)
    {
      bid_t game_nt = bid_strategy_find (state, 3, NO_TRUMP);
      if (game_nt.type == BID_CALL)
        return game_nt;
    }

  /* Game in major: 13+ with long major */
  if (eval->total_pts >= 13)
    {
      if (eval->length[SPADE] >= 5)
        {
          bid_t game = bid_strategy_find (state, 4, SPADE);
          if (game.type == BID_CALL)
            return game;
        }
      if (eval->length[HEART] >= 5)
        {
          bid_t game = bid_strategy_find (state, 4, HEART);
          if (game.type == BID_CALL)
            return game;
        }
    }

  /* Open 1NT: balanced 15-17 */
  if (eval->hcp >= 15 && eval->hcp <= 17 && eval->balanced)
    {
      bid_t nt = bid_strategy_find (state, 1, NO_TRUMP);
      if (nt.type == BID_CALL)
        return nt;
    }

  /* Non-vul sacrifice vs opponent game */
  if (!vul && state->contract_level >= 4)
    {
      direction_t opp_team_player = (direction_t)((player + 1) % 4);
      bool opp_vul = auction_is_vulnerable (state, opp_team_player);

      if (opp_vul && eval->longest_length >= 6)
        {
          bid_t sac = bid_strategy_find (state, state->contract_level + 1,
                                         (color_t)eval->longest_suit);
          if (sac.type == BID_CALL)
            return sac;
        }
    }

  /* Open 1-level: 12+ HCP */
  if (eval->hcp >= 12)
    return bid_strategy_find (state, 1, (color_t)eval->longest_suit);

  /* Pass */
  bid_t pass = { player, BID_PASS, 0, CLUB };
  return pass;
}

/* ------------------------------------------------------------------ */
/*  Defensive strategy                                                  */
/* ------------------------------------------------------------------ */

bid_t
bid_strategy_defensive (const game_t *state, const hand_eval_t *eval,
                        const int scores[4])
{
  (void)scores; /* unused */

  direction_t player = state->current_player;
  bool vul = auction_is_vulnerable (state, player);
  int min_hcp = vul ? 14 : 12;

  bid_t pass = { player, BID_PASS, 0, CLUB };

  /* Below minimum: always pass */
  if (eval->hcp < min_hcp)
    return pass;

  /* Solid NT range: balanced 14-17 */
  if (eval->hcp >= 14 && eval->hcp <= 17 && eval->balanced)
    {
      bid_t nt = bid_strategy_find (state, 1, NO_TRUMP);
      if (nt.type == BID_CALL)
        return nt;
    }

  /* Game in NT: only with 17+ and confirmed stopper in all suits */
  if (eval->total_pts >= 17 && eval->balanced)
    {
      bool all_stops = eval->has_stopper[CLUB] && eval->has_stopper[DIAMOND]
                       && eval->has_stopper[HEART] && eval->has_stopper[SPADE];
      if (all_stops)
        {
          bid_t game = bid_strategy_find (state, 3, NO_TRUMP);
          if (game.type == BID_CALL)
            return game;
        }
    }

  /* Game in major: only 17+ with long suit */
  if (eval->total_pts >= 17)
    {
      if (eval->length[SPADE] >= 5)
        {
          bid_t g = bid_strategy_find (state, 4, SPADE);
          if (g.type == BID_CALL)
            return g;
        }
      if (eval->length[HEART] >= 5)
        {
          bid_t g = bid_strategy_find (state, 4, HEART);
          if (g.type == BID_CALL)
            return g;
        }
    }

  /* Safe 1-level opening */
  if (eval->hcp >= min_hcp && state->contract_level == 0)
    {
      bid_t open = bid_strategy_find (state, 1, (color_t)eval->longest_suit);
      if (open.type == BID_CALL)
        return open;
    }

  return pass;
}

/* ------------------------------------------------------------------ */
/*  Strategist strategy                                                 */
/* ------------------------------------------------------------------ */

bid_t
bid_strategy_strategist (const game_t *state, const hand_eval_t *eval,
                         const int scores[4])
{
  (void)scores;
  direction_t player = state->current_player;
  bool vul = auction_is_vulnerable (state, player);

  bid_t pass = { player, BID_PASS, 0, CLUB };

  /* Preempt: 7-card suit, weak hand — disrupt opponents */
  if (eval->longest_length >= 7 && eval->hcp <= 10 && !vul)
    {
      bid_t preempt
          = bid_strategy_find (state, 3, (color_t)eval->longest_suit);
      if (preempt.type == BID_CALL)
        return preempt;
    }

  /* Sacrifice: non-vul vs vul opponents at game level */
  if (!vul && state->contract_level >= 4 && eval->longest_length >= 6)
    {
      direction_t opp = (direction_t)((player + 1) % 4);
      if (auction_is_vulnerable (state, opp))
        {
          /* Check if sacrifice is mathematically cheaper */
          int their_score = bid_eval_expected_score (
              state, state->contract_level, state->trump,
              state->contract_level + 6);
          int sac_level = state->contract_level + 1;
          int our_tricks = eval->total_pts / 5; /* rough estimate */
          int sac_score = bid_eval_expected_score (
              state, sac_level, (color_t)eval->longest_suit, our_tricks);

          if (-sac_score < their_score)
            {
              bid_t sac = bid_strategy_find (state, sac_level,
                                             (color_t)eval->longest_suit);
              if (sac.type == BID_CALL)
                return sac;
            }
        }
    }

  /* Part-score competition: 10+ HCP, 5-card fit, one level above */
  if (eval->hcp >= 10 && eval->longest_length >= 5
      && state->contract_level > 0)
    {
      bid_t compete = bid_strategy_find (state, state->contract_level + 1,
                                         (color_t)eval->longest_suit);
      if (compete.type == BID_CALL)
        return compete;
    }

  /* Standard opening: 12+ HCP */
  if (eval->hcp >= 12 && state->contract_level == 0)
    return bid_strategy_find (state, 1, (color_t)eval->longest_suit);

  return pass;
}
