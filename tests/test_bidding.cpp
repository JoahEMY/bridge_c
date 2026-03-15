/**
 * @file test_bidding.cpp
 * @brief GoogleTest suite for bidding.c (F11 / F37)
 *
 * Tests are stateless — no game_t needed, just bid_t arrays.
 */

#include <gtest/gtest.h>

extern "C"
{
#include "core/bidding.h"
#include "core/game.h"
}

/* =========================================================================
 * Helpers
 * ========================================================================= */

static bid_t
make_call (direction_t bidder, int level, color_t strain)
{
  bid_t b;
  b.bidder = bidder;
  b.type = BID_CALL;
  b.level = level;
  b.strain = strain;
  return b;
}

static bid_t
make_pass (direction_t bidder)
{
  bid_t b;
  b.bidder = bidder;
  b.type = BID_PASS;
  b.level = 0;
  b.strain = NO_TRUMP;
  return b;
}

static bid_t
make_double (direction_t bidder)
{
  bid_t b;
  b.bidder = bidder;
  b.type = BID_DOUBLE;
  b.level = 0;
  b.strain = NO_TRUMP;
  return b;
}

static bid_t
make_redouble (direction_t bidder)
{
  bid_t b;
  b.bidder = bidder;
  b.type = BID_REDOUBLE;
  b.level = 0;
  b.strain = NO_TRUMP;
  return b;
}

/* =========================================================================
 * bidding_is_valid — PASS
 * ========================================================================= */

TEST (BiddingIsValid, PassAlwaysLegal)
{
  bid_t pass = make_pass (NORTH);
  EXPECT_TRUE (bidding_is_valid (nullptr, 0, pass));
}

TEST (BiddingIsValid, PassLegalMidAuction)
{
  bid_t history[] = { make_call (NORTH, 1, CLUB) };
  bid_t pass = make_pass (EAST);
  EXPECT_TRUE (bidding_is_valid (history, 1, pass));
}

/* =========================================================================
 * bidding_is_valid — BID_CALL
 * ========================================================================= */

TEST (BiddingIsValid, FirstCallAnyLevelLegal)
{
  bid_t call = make_call (NORTH, 1, CLUB);
  EXPECT_TRUE (bidding_is_valid (nullptr, 0, call));
}

TEST (BiddingIsValid, CallHigherRankLegal)
{
  bid_t history[] = { make_call (NORTH, 1, CLUB) };
  bid_t call = make_call (EAST, 1, DIAMOND);
  EXPECT_TRUE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallSameRankIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART) };
  bid_t call = make_call (EAST, 1, HEART);
  EXPECT_FALSE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallLowerRankIllegal)
{
  bid_t history[] = { make_call (NORTH, 2, HEART) };
  bid_t call = make_call (EAST, 1, SPADE);
  EXPECT_FALSE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallSameLevelLowerStrainIllegal)
{
  bid_t history[] = { make_call (NORTH, 2, HEART) };
  bid_t call = make_call (EAST, 2, CLUB); /* 2C < 2H */
  EXPECT_FALSE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallHigherLevelAlwaysLegal)
{
  bid_t history[] = { make_call (NORTH, 3, NO_TRUMP) };
  bid_t call = make_call (EAST, 4, CLUB);
  EXPECT_TRUE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallLevel7NTMaximum)
{
  bid_t history[] = { make_call (NORTH, 6, NO_TRUMP) };
  bid_t call = make_call (EAST, 7, NO_TRUMP);
  EXPECT_TRUE (bidding_is_valid (history, 1, call));
}

TEST (BiddingIsValid, CallLevelZeroIllegal)
{
  /* Level 0 is out of range — must be rejected */
  bid_t call = make_call (NORTH, 0, HEART);
  EXPECT_FALSE (bidding_is_valid (nullptr, 0, call));
}

TEST (BiddingIsValid, CallLevel8Illegal)
{
  /* Level 8 is out of range — must be rejected */
  bid_t call = make_call (NORTH, 8, CLUB);
  EXPECT_FALSE (bidding_is_valid (nullptr, 0, call));
}

/* =========================================================================
 * bidding_is_valid — BID_DOUBLE
 * ========================================================================= */

TEST (BiddingIsValid, DoubleOpponentCallLegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART) };
  bid_t dbl = make_double (EAST); /* EAST opposes NORTH */
  EXPECT_TRUE (bidding_is_valid (history, 1, dbl));
}

TEST (BiddingIsValid, DoubleOwnCallIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART) };
  bid_t dbl = make_double (SOUTH); /* SOUTH partners NORTH */
  EXPECT_FALSE (bidding_is_valid (history, 1, dbl));
}

TEST (BiddingIsValid, DoubleAlreadyDoubledIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART), make_double (EAST) };
  bid_t dbl
      = make_double (WEST); /* WEST also opposes NORTH but already doubled */
  EXPECT_FALSE (bidding_is_valid (history, 2, dbl));
}

TEST (BiddingIsValid, DoubleWithInterveningPassesLegal)
{
  bid_t history[]
      = { make_call (NORTH, 1, HEART), make_pass (EAST), make_pass (SOUTH) };
  bid_t dbl = make_double (WEST);
  EXPECT_TRUE (bidding_is_valid (history, 3, dbl));
}

TEST (BiddingIsValid, DoubleNoCallIllegal)
{
  bid_t history[] = { make_pass (NORTH) };
  bid_t dbl = make_double (EAST);
  EXPECT_FALSE (bidding_is_valid (history, 1, dbl));
}

/* =========================================================================
 * bidding_is_valid — BID_REDOUBLE
 * ========================================================================= */

TEST (BiddingIsValid, RedoubleOpponentDoubleLegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART), make_double (EAST) };
  bid_t rdbl = make_redouble (NORTH); /* NORTH's team was doubled by EAST */
  EXPECT_TRUE (bidding_is_valid (history, 2, rdbl));
}

TEST (BiddingIsValid, RedoubleOwnDoubleIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART), make_double (EAST) };
  bid_t rdbl
      = make_redouble (WEST); /* WEST partners EAST (same team as doubler) */
  EXPECT_FALSE (bidding_is_valid (history, 2, rdbl));
}

TEST (BiddingIsValid, RedoubleAlreadyRedoubledIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART), make_double (EAST),
                      make_redouble (NORTH) };
  bid_t rdbl = make_redouble (SOUTH);
  EXPECT_FALSE (bidding_is_valid (history, 3, rdbl));
}

TEST (BiddingIsValid, RedoubleNoDoubleIllegal)
{
  bid_t history[] = { make_call (NORTH, 1, HEART) };
  bid_t rdbl = make_redouble (EAST);
  EXPECT_FALSE (bidding_is_valid (history, 1, rdbl));
}

/* =========================================================================
 * bidding_is_over
 * ========================================================================= */

TEST (BiddingIsOver, EmptyAuctionNotOver)
{
  EXPECT_FALSE (bidding_is_over (nullptr, 0));
}

TEST (BiddingIsOver, ThreeBidsNotOver)
{
  bid_t h[] = { make_pass (NORTH), make_pass (EAST), make_pass (SOUTH) };
  EXPECT_FALSE (bidding_is_over (h, 3));
}

TEST (BiddingIsOver, FourPassesPassedOut)
{
  bid_t h[] = { make_pass (NORTH), make_pass (EAST), make_pass (SOUTH),
                make_pass (WEST) };
  EXPECT_TRUE (bidding_is_over (h, 4));
}

TEST (BiddingIsOver, CallThenThreePassesOver)
{
  bid_t h[] = { make_call (NORTH, 1, HEART), make_pass (EAST),
                make_pass (SOUTH), make_pass (WEST) };
  EXPECT_TRUE (bidding_is_over (h, 4));
}

TEST (BiddingIsOver, DoubleFollowedByThreePassesOver)
{
  /* Call, double, then 3 passes ends the auction */
  bid_t h[] = { make_call (NORTH, 1, HEART), make_double (EAST),
                make_pass (SOUTH), make_pass (WEST), make_pass (NORTH) };
  EXPECT_TRUE (bidding_is_over (h, 5));
}

TEST (BiddingIsOver, RedoubleFollowedByThreePassesOver)
{
  bid_t h[] = { make_call (NORTH, 1, HEART), make_double (EAST),
                make_redouble (NORTH),       make_pass (EAST),
                make_pass (SOUTH),           make_pass (WEST) };
  EXPECT_TRUE (bidding_is_over (h, 6));
}

TEST (BiddingIsOver, CallThenTwoPassesNotOver)
{
  bid_t h[]
      = { make_call (NORTH, 1, HEART), make_pass (EAST), make_pass (SOUTH) };
  EXPECT_FALSE (bidding_is_over (h, 3));
}

TEST (BiddingIsOver, LongAuctionEndsWithThreePasses)
{
  bid_t h[] = { make_call (NORTH, 1, HEART), make_call (EAST, 2, SPADE),
                make_call (SOUTH, 3, HEART), make_pass (WEST),
                make_pass (NORTH),           make_pass (EAST) };
  EXPECT_TRUE (bidding_is_over (h, 6));
}

/* =========================================================================
 * bidding_get_contract
 * ========================================================================= */

TEST (BiddingGetContract, PassedOutContract)
{
  bid_t h[] = { make_pass (NORTH), make_pass (EAST), make_pass (SOUTH),
                make_pass (WEST) };
  contract_t c = bidding_get_contract (h, 4);
  EXPECT_TRUE (c.passed_out);
}

TEST (BiddingGetContract, SimpleContractLevel)
{
  bid_t h[] = { make_call (NORTH, 4, HEART), make_pass (EAST),
                make_pass (SOUTH), make_pass (WEST) };
  contract_t c = bidding_get_contract (h, 4);
  EXPECT_EQ (c.level, 4);
  EXPECT_EQ (c.strain, HEART);
  EXPECT_FALSE (c.passed_out);
}

TEST (BiddingGetContract, DeclarerIsFirstToNameStrain)
{
  /* SOUTH names HEART first, NORTH raises → SOUTH is declarer */
  bid_t h[] = { make_call (EAST, 1, SPADE), make_pass (SOUTH),
                make_call (WEST, 2, SPADE), make_pass (NORTH),
                make_call (EAST, 4, SPADE), make_pass (SOUTH),
                make_pass (WEST),           make_pass (NORTH) };
  contract_t c = bidding_get_contract (h, 8);
  EXPECT_EQ (c.strain, SPADE);
  EXPECT_EQ (c.declarer, EAST); /* EAST first named SPADE */
}

TEST (BiddingGetContract, NormalDoubledStatus)
{
  bid_t h[] = { make_call (NORTH, 4, HEART), make_pass (EAST),
                make_pass (SOUTH), make_pass (WEST) };
  contract_t c = bidding_get_contract (h, 4);
  EXPECT_EQ (c.doubled, 0);
}

TEST (BiddingGetContract, DoubledStatus)
{
  bid_t h[] = { make_call (NORTH, 4, HEART), make_double (EAST),
                make_pass (SOUTH), make_pass (WEST), make_pass (NORTH) };
  contract_t c = bidding_get_contract (h, 5);
  EXPECT_EQ (c.doubled, 1);
}

TEST (BiddingGetContract, RedoubledStatus)
{
  bid_t h[] = { make_call (NORTH, 4, HEART), make_double (EAST),
                make_redouble (NORTH),       make_pass (EAST),
                make_pass (SOUTH),           make_pass (WEST) };
  contract_t c = bidding_get_contract (h, 6);
  EXPECT_EQ (c.doubled, 2);
}

TEST (BiddingGetContract, DoubleThreePassesContractFields)
{
  /* After double + 3 passes the contract must be doubled (not redoubled),
   * declarer is still the one who made the winning call. */
  bid_t h[] = { make_call (EAST, 3, SPADE), make_double (SOUTH),
                make_pass (WEST),           make_pass (NORTH),
                make_pass (EAST) };
  contract_t c = bidding_get_contract (h, 5);
  EXPECT_FALSE (c.passed_out);
  EXPECT_EQ (c.level, 3);
  EXPECT_EQ (c.strain, SPADE);
  EXPECT_EQ (c.declarer, EAST);
  EXPECT_EQ (c.doubled, 1);
}
