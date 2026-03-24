/**
 * @file test_save_load.cpp
 * @brief Full Round-Trip Integration Tests for the Persistence System (F21)
 *
 * Verifies that state == load(save(state)) across all phases of the game.
 */

#include <fstream>
#include <gtest/gtest.h>
#include <sstream>

extern "C"
{
#include "core/card.h"
#include "core/game.h"
#include "core/save.h"
}

/* =========================================================================
 * Deep Equality Helper
 * ========================================================================= */
static testing::AssertionResult
GameEquals (const game_t *a, const game_t *b)
{
  // Settings (F23)
  if (a->settings.debug != b->settings.debug)
    return testing::AssertionFailure () << "Settings debug mismatch.";
  if (a->settings.random_seed != b->settings.random_seed)
    return testing::AssertionFailure () << "Settings random_seed mismatch.";
  if (a->settings.turns_limit != b->settings.turns_limit)
    return testing::AssertionFailure () << "Settings turns_limit mismatch.";
  if (a->settings.ai_time != b->settings.ai_time)
    return testing::AssertionFailure () << "Settings ai_time mismatch.";
  if (a->settings.ai_mode != b->settings.ai_mode)
    return testing::AssertionFailure () << "Settings ai_mode mismatch.";
  if (strcmp (a->settings.shuffle_algo, b->settings.shuffle_algo) != 0)
    return testing::AssertionFailure () << "Settings shuffle_algo mismatch.";
  if (a->settings.ai_expecti_depth != b->settings.ai_expecti_depth)
    return testing::AssertionFailure ()
           << "Settings ai_expecti_depth mismatch.";
  if (a->settings.ai_pimc_samples != b->settings.ai_pimc_samples)
    return testing::AssertionFailure ()
           << "Settings ai_pimc_samples mismatch.";
  if (strcmp (a->settings.ai_expecti_scoring, b->settings.ai_expecti_scoring)
      != 0)
    return testing::AssertionFailure ()
           << "Settings ai_expecti_scoring mismatch.";
  if (a->settings.blitz != b->settings.blitz)
    return testing::AssertionFailure () << "Settings blitz mismatch.";

  // Game State Meta (F24)
  if (a->current_player != b->current_player)
    return testing::AssertionFailure () << "Current player mismatch.";
  if (a->vulnerability != b->vulnerability)
    return testing::AssertionFailure () << "Vulnerability mismatch.";
  if (a->dealer != b->dealer)
    return testing::AssertionFailure () << "Dealer mismatch.";
  if (a->phase != b->phase)
    return testing::AssertionFailure () << "Phase mismatch.";

  // Contract
  if (a->contract_level != b->contract_level)
    return testing::AssertionFailure () << "Contract level mismatch.";
  if (a->contract_level > 0)
    {
      if (a->trump != b->trump)
        return testing::AssertionFailure () << "Trump mismatch.";
      if (a->declarer != b->declarer)
        return testing::AssertionFailure () << "Declarer mismatch.";
      if (a->dummy != b->dummy)
        return testing::AssertionFailure () << "Dummy mismatch.";
    }

  // Current hands & initial hands
  for (int i = 0; i < 4; i++)
    {
      direction_t d = (direction_t)i;
      for (int c = SPADE; c >= CLUB; c--)
        {
          color_t color = (color_t)c;
          if (a->initial_hands[d].suits[color]
              != b->initial_hands[d].suits[color])
            return testing::AssertionFailure ()
                   << "Initial hand mismatch for player " << i << " suit "
                   << c;
          if (a->player_list[d].hand.suits[color]
              != b->player_list[d].hand.suits[color])
            return testing::AssertionFailure ()
                   << "Current hand mismatch for player " << i << " suit "
                   << c;
        }
      if (a->player_list[d].tricks_won != b->player_list[d].tricks_won)
        return testing::AssertionFailure ()
               << "Tricks won mismatch for player " << i;
      if (a->player_list[d].is_ai != b->player_list[d].is_ai)
        return testing::AssertionFailure ()
               << "is_ai mismatch for player " << i;
    }

  // Bidding History
  if (a->bid_count != b->bid_count)
    return testing::AssertionFailure ()
           << "Bid count mismatch: " << a->bid_count << " vs " << b->bid_count;
  for (int i = 0; i < a->bid_count; i++)
    {
      if (a->bids[i].type != b->bids[i].type)
        return testing::AssertionFailure ()
               << "Bid type mismatch at index " << i;
      if (a->bids[i].type == BID_CALL)
        {
          if (a->bids[i].level != b->bids[i].level)
            return testing::AssertionFailure ()
                   << "Bid level mismatch at index " << i;
          if (a->bids[i].strain != b->bids[i].strain)
            return testing::AssertionFailure ()
                   << "Bid strain mismatch at index " << i;
        }
    }

  // Played tricks (F25)
  if (a->played_trick_count != b->played_trick_count)
    return testing::AssertionFailure ()
           << "played_trick_count mismatch: " << a->played_trick_count
           << " vs " << b->played_trick_count;
  for (int t = 0; t < a->played_trick_count; t++)
    {
      if (a->played_tricks[t].leader != b->played_tricks[t].leader)
        return testing::AssertionFailure ()
               << "Trick " << t << " leader mismatch.";
      if (a->played_tricks[t].winner != b->played_tricks[t].winner)
        return testing::AssertionFailure ()
               << "Trick " << t << " winner mismatch.";
      for (int d = 0; d < 4; d++)
        {
          if (a->played_tricks[t].cards[d].id
              != b->played_tricks[t].cards[d].id)
            return testing::AssertionFailure ()
                   << "Trick " << t << " card mismatch for player " << d;
        }
    }

  // Current trick (only meaningful in PHASE_PLAY)
  if (a->phase == PHASE_PLAY)
    {
      if (a->current_trick.leader != b->current_trick.leader)
        return testing::AssertionFailure ()
               << "current_trick leader mismatch.";
      for (int d = 0; d < 4; d++)
        {
          if (a->current_trick.cards[d].id != b->current_trick.cards[d].id)
            return testing::AssertionFailure ()
                   << "current_trick card mismatch for player " << d;
        }
    }

  return testing::AssertionSuccess ();
}

/* =========================================================================
 * Full Round Trip (Bidding)
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, BiddingPhaseRoundTrip)
{
  game_t *original = game_new ();

  original->settings.random_seed = 42;
  original->vulnerability = VULN_NS;
  game_deal (original);

  original->phase = PHASE_BIDDING;
  original->dealer = NORTH;
  original->current_player = EAST;

  original->bid_count = 3;
  original->bids[0] = { NORTH, BID_CALL, 1, SPADE };
  original->bids[1] = { EAST, BID_PASS, 0, NO_TRUMP };
  original->bids[2] = { SOUTH, BID_CALL, 2, SPADE };

  const char *filename = "/tmp/bridge_round_trip_bidding.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Full Round Trip (Play Phase — no tricks played yet)
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, PlayPhaseRoundTrip)
{
  game_t *original = game_new ();

  original->settings.ai_mode = AI_PIMC;
  original->settings.ai_time = 10;

  game_deal (original);
  original->phase = PHASE_PLAY;
  original->dealer = WEST;
  original->vulnerability = VULN_EW;

  original->contract_level = 4;
  original->trump = HEART;
  original->declarer = SOUTH;
  original->dummy = NORTH;

  original->bid_count = 4;
  original->bids[0] = { WEST, BID_PASS, 0, NO_TRUMP };
  original->bids[1] = { NORTH, BID_PASS, 0, NO_TRUMP };
  original->bids[2] = { EAST, BID_PASS, 0, NO_TRUMP };
  original->bids[3] = { SOUTH, BID_CALL, 4, HEART };

  original->player_list[NORTH].tricks_won = 4;
  original->player_list[EAST].tricks_won = 2;

  const char *filename = "/tmp/bridge_round_trip_play.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Full Round Trip (Finished Phase)
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, FinishedPhaseRoundTrip)
{
  game_t *original = game_new ();
  game_deal (original);

  original->phase = PHASE_FINISHED;
  original->dealer = SOUTH;
  original->vulnerability = VULN_ALL;

  original->contract_level = 7;
  original->trump = NO_TRUMP;
  original->declarer = NORTH;
  original->dummy = SOUTH;

  original->player_list[NORTH].tricks_won = 13;
  original->player_list[EAST].tricks_won = 0;

  const char *filename = "/tmp/bridge_round_trip_finished.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Round Trip — played_tricks[] array persisted and restored (F25)
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, PlayedTricksRoundTrip)
{
  game_t *original = game_new ();
  game_deal (original);

  original->phase = PHASE_PLAY;
  original->dealer = NORTH;
  original->current_player = EAST; /* after trick 0, EAST leads trick 1 */
  original->vulnerability = VULN_NONE;
  original->contract_level = 3;
  original->trump = SPADE;
  original->declarer = SOUTH;
  original->dummy = NORTH;

  original->bid_count = 1;
  original->bids[0] = { NORTH, BID_CALL, 3, SPADE };

  /* Simulate two completed tricks */
  original->played_trick_count = 2;

  /* Trick 0: NORTH leads, each player plays one card, EAST wins */
  original->played_tricks[0].leader = NORTH;
  original->played_tricks[0].winner = EAST;
  original->played_tricks[0].cards[NORTH] = card_create (HEART, ACE);
  original->played_tricks[0].cards[EAST] = card_create (SPADE, KING);
  original->played_tricks[0].cards[SOUTH] = card_create (HEART, TWO);
  original->played_tricks[0].cards[WEST] = card_create (HEART, THREE);

  /* Trick 1: EAST leads, WEST wins */
  original->played_tricks[1].leader = EAST;
  original->played_tricks[1].winner = WEST;
  original->played_tricks[1].cards[NORTH] = card_create (DIAMOND, JACK);
  original->played_tricks[1].cards[EAST] = card_create (DIAMOND, TWO);
  original->played_tricks[1].cards[SOUTH] = card_create (DIAMOND, THREE);
  original->played_tricks[1].cards[WEST] = card_create (DIAMOND, ACE);

  /* Per spec F24, Tricks-NS/EW are team totals. The loader restores the NS
   * total onto NORTH and EW total onto EAST (SOUTH and WEST = 0). Tests must
   * use this convention so the round-trip is lossless. */
  original->player_list[NORTH].tricks_won = 0; /* NS team: 0 tricks */
  original->player_list[SOUTH].tricks_won = 0;
  original->player_list[EAST].tricks_won
      = 2; /* EW team: 2 tricks, stored on EAST */
  original->player_list[WEST].tricks_won = 0;

  /* initial_hands must be set (they represent the original deal) */
  for (int i = 0; i < 4; i++)
    {
      original->initial_hands[i] = original->player_list[i].hand;
      hand_add_card (&original->initial_hands[i],
                     original->played_tricks[0].cards[i]);
      hand_add_card (&original->initial_hands[i],
                     original->played_tricks[1].cards[i]);

      original->player_list[i].hand = original->initial_hands[i];
      hand_remove_card (&original->player_list[i].hand,
                        original->played_tricks[0].cards[i]);
      hand_remove_card (&original->player_list[i].hand,
                        original->played_tricks[1].cards[i]);
    }

  const char *filename = "/tmp/bridge_played_tricks.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Round Trip — CurrentTrick and InitialHands in mid-trick PHASE_PLAY (F24)
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, CurrentTrickRoundTrip)
{
  game_t *original = game_new ();
  game_deal (original);

  original->phase = PHASE_PLAY;
  original->dealer = SOUTH;
  original->vulnerability = VULN_NS;
  original->contract_level = 4;
  original->trump = HEART;
  original->declarer = WEST;
  original->dummy = EAST;

  original->bid_count = 1;
  original->bids[0] = { SOUTH, BID_CALL, 4, HEART };

  /* One completed trick */
  original->played_trick_count = 1;
  original->played_tricks[0].leader = NORTH;
  original->played_tricks[0].winner = SOUTH;
  original->played_tricks[0].cards[NORTH] = card_create (CLUB, KING);
  original->played_tricks[0].cards[EAST] = card_create (CLUB, ACE);
  original->played_tricks[0].cards[SOUTH]
      = card_create (HEART, TWO); /* trump */
  original->played_tricks[0].cards[WEST] = card_create (CLUB, THREE);
  /* NS team won 1 trick. Per loader convention: store on NORTH, SOUTH=0. */
  original->player_list[NORTH].tricks_won = 1;
  original->player_list[SOUTH].tricks_won = 0;

  /* In-progress trick: WEST leads, NORTH played, EAST played, SOUTH to play */
  original->current_trick.leader = WEST;
  original->current_trick.cards[WEST] = card_create (DIAMOND, QUEEN);
  original->current_trick.cards[NORTH] = card_create (DIAMOND, JACK);
  original->current_trick.cards[EAST] = card_create (DIAMOND, ACE);
  original->current_trick.cards[SOUTH].id = -1; /* not yet played */
  original->current_player = SOUTH;

  /* Snapshot initial_hands (before any tricks were played) */
  for (int i = 0; i < 4; i++)
    {
      original->initial_hands[i] = original->player_list[i].hand;
      hand_add_card (&original->initial_hands[i],
                     original->played_tricks[0].cards[i]);
      if (original->current_trick.cards[i].id != -1)
        {
          hand_add_card (&original->initial_hands[i],
                         original->current_trick.cards[i]);
        }

      original->player_list[i].hand = original->initial_hands[i];
      hand_remove_card (&original->player_list[i].hand,
                        original->played_tricks[0].cards[i]);
      if (original->current_trick.cards[i].id != -1)
        {
          hand_remove_card (&original->player_list[i].hand,
                            original->current_trick.cards[i]);
        }
    }

  const char *filename = "/tmp/bridge_current_trick.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Round Trip — Double and Redouble survive serialization (F24)
 *
 * Auction: N:1S  E:X  S:XX  W:P  N:P  E:P
 * Verifies that BID_DOUBLE and BID_REDOUBLE are written and re-read correctly.
 * ========================================================================= */
TEST (SaveLoadIntegrationTest, DoubleRedoubleRoundTrip)
{
  game_t *original = game_new ();
  game_deal (original);

  original->phase = PHASE_PLAY;
  original->dealer = NORTH;
  original->current_player = NORTH;
  original->vulnerability = VULN_ALL;
  original->contract_level = 1;
  original->trump = SPADE;
  original->declarer = NORTH;
  original->dummy = SOUTH;

  /* Auction: N:1S  E:X  S:XX  W:P  N:P  E:P */
  original->bid_count = 6;
  original->bids[0] = { NORTH, BID_CALL, 1, SPADE };
  original->bids[1] = { EAST, BID_DOUBLE, 0, NO_TRUMP };
  original->bids[2] = { SOUTH, BID_REDOUBLE, 0, NO_TRUMP };
  original->bids[3] = { WEST, BID_PASS, 0, NO_TRUMP };
  original->bids[4] = { NORTH, BID_PASS, 0, NO_TRUMP };
  original->bids[5] = { EAST, BID_PASS, 0, NO_TRUMP };

  original->player_list[NORTH].tricks_won = 0;
  original->player_list[EAST].tricks_won = 0;

  for (int i = 0; i < 4; i++)
    original->initial_hands[i] = original->player_list[i].hand;

  const char *filename = "/tmp/bridge_double_redouble.txt";
  ASSERT_TRUE (save_to_file (original, filename));

  game_t *loaded = game_new ();
  ASSERT_TRUE (load_from_file (loaded, filename));

  EXPECT_TRUE (GameEquals (original, loaded));

  /* Explicitly verify the bid sequence survived intact */
  ASSERT_EQ (loaded->bid_count, 6);
  EXPECT_EQ (loaded->bids[0].type, BID_CALL);
  EXPECT_EQ (loaded->bids[0].level, 1);
  EXPECT_EQ (loaded->bids[0].strain, SPADE);
  EXPECT_EQ (loaded->bids[1].type, BID_DOUBLE);
  EXPECT_EQ (loaded->bids[2].type, BID_REDOUBLE);
  EXPECT_EQ (loaded->bids[3].type, BID_PASS);
  EXPECT_EQ (loaded->bids[4].type, BID_PASS);
  EXPECT_EQ (loaded->bids[5].type, BID_PASS);

  game_free (original);
  game_free (loaded);
}

/* =========================================================================
 * Negative Tests — Robustness of load_from_file() (F21)
 * ========================================================================= */

/* 1. File does not exist → must return false without crashing */
TEST (SaveLoadRobustnessTest, LoadNonExistentFile)
{
  game_t *g = game_new ();
  bool result = load_from_file (g, "/tmp/this_file_does_not_exist_bridge.txt");
  EXPECT_FALSE (result)
      << "load_from_file should return false for a non-existent file.";
  game_free (g);
}

/* 2. File exists but [game] section is absent → must return false */
TEST (SaveLoadRobustnessTest, LoadMissingGameSection)
{
  const char *content = "[settings]\n"
                        "debug=false\n"
                        "random-seed=0\n"
                        "turns-limit=52\n"
                        "ai-time=2\n"
                        "ai-mode=expectiminimax\n";

  const char *filename = "/tmp/bridge_missing_game.txt";
  FILE *f = fopen (filename, "w");
  ASSERT_NE (f, nullptr);
  fputs (content, f);
  fclose (f);

  game_t *g = game_new ();
  bool result = load_from_file (g, filename);
  EXPECT_FALSE (result)
      << "load_from_file should return false when [game] is absent.";
  game_free (g);
}

/* 3. Invalid card value in a hand line ("S: Z 14") → must return false */
TEST (SaveLoadRobustnessTest, LoadInvalidCardValue)
{
  const char *content = "[settings]\n"
                        "debug=false\n"
                        "random-seed=0\n"
                        "turns-limit=52\n"
                        "ai-time=2\n"
                        "ai-mode=expectiminimax\n"
                        "\n"
                        "[game]\n"
                        "North\n"
                        "North\n"
                        " S: Z 14\n"
                        " H: _ _ _\n"
                        " D: _ _ _\n"
                        " C: _ _ _\n"
                        "East\n"
                        " S: _ _ _\n"
                        " H: _ _ _\n"
                        " D: _ _ _\n"
                        " C: _ _ _\n"
                        "South\n"
                        " S: _ _ _\n"
                        " H: _ _ _\n"
                        " D: _ _ _\n"
                        " C: _ _ _\n"
                        "West\n"
                        " S: _ _ _\n"
                        " H: _ _ _\n"
                        " D: _ _ _\n"
                        " C: _ _ _\n";

  const char *filename = "/tmp/bridge_invalid_card.txt";
  FILE *f = fopen (filename, "w");
  ASSERT_NE (f, nullptr);
  fputs (content, f);
  fclose (f);

  game_t *g = game_new ();
  bool result = load_from_file (g, filename);
  EXPECT_FALSE (result)
      << "load_from_file should return false on invalid card value.";
  game_free (g);
}

/* 4. Unknown section header → must return false */
TEST (SaveLoadRobustnessTest, LoadUnknownSection)
{
  const char *content = "[settings]\n"
                        "debug=false\n"
                        "random-seed=0\n"
                        "turns-limit=52\n"
                        "ai-time=2\n"
                        "ai-mode=expectiminimax\n"
                        "\n"
                        "[unknown_section]\n"
                        "foo=bar\n";

  const char *filename = "/tmp/bridge_unknown_section.txt";
  FILE *f = fopen (filename, "w");
  ASSERT_NE (f, nullptr);
  fputs (content, f);
  fclose (f);

  game_t *g = game_new ();
  bool result = load_from_file (g, filename);
  EXPECT_FALSE (result)
      << "load_from_file should return false on unknown section.";
  game_free (g);
}
