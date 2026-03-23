/**
 * @file test_history.cpp
 * @brief Tests for history_write() — F25 [history] section
 *
 * We capture history_write() output via a FILE* opened on a temp file,
 * then read it back and assert on its contents.
 */

#include <cstdio>
#include <cstring>
#include <fstream>
#include <gtest/gtest.h>
#include <sstream>
#include <string>

extern "C"
{
#include "core/card.h"
#include "core/game.h"
#include "core/history.h"
#include "core/player.h"
}

/* ─── helpers ────────────────────────────────────────────────────────────────
 */

static const char *TMP = "/tmp/bridge_test_history.txt";

/** Run history_write into TMP, return file contents as std::string. */
static std::string
capture (const game_t *state, int deal = 0)
{
  FILE *f = fopen (TMP, "w");
  if (!f)
    return "";
  history_write (f, state, deal);
  fclose (f);

  std::ifstream ifs (TMP);
  std::ostringstream ss;
  ss << ifs.rdbuf ();
  return ss.str ();
}

/** True if needle is found anywhere in haystack. */
static bool
contains (const std::string &hay, const char *needle)
{
  return hay.find (needle) != std::string::npos;
}

/* ─── fixture ────────────────────────────────────────────────────────────────
 */

class HistoryTest : public ::testing::Test
{
protected:
  game_t *g = nullptr;

  void
  SetUp () override
  {
    g = game_new ();
    game_deal (g);
    g->phase = PHASE_PLAY;
    g->vulnerability = VULN_NONE;
    g->contract_level = 4;
    g->trump = HEART;
    g->dealer = SOUTH;
  }

  void
  TearDown () override
  {
    game_free (g);
    remove (TMP);
  }
};

/* ─── Header line tests
 * ───────────────────────────────────────────────────────
 */

TEST_F (HistoryTest, HeaderContainsDealNumber)
{
  std::string out = capture (g, 3);
  EXPECT_TRUE (contains (out, "3.")) << "Deal number '3.' missing";
}

TEST_F (HistoryTest, HeaderContainsContractLevel)
{
  // contract_level = 4, trump = HEART → "4H"
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "4H")) << "Contract '4H' not found";
}

TEST_F (HistoryTest, HeaderContainsVulnerabilityNone)
{
  g->vulnerability = VULN_NONE;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "None Vuln"));
}

TEST_F (HistoryTest, HeaderContainsVulnerabilityNS)
{
  g->vulnerability = VULN_NS;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "NS Vuln"));
}

TEST_F (HistoryTest, HeaderContainsVulnerabilityEW)
{
  g->vulnerability = VULN_EW;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "EW Vuln"));
}

TEST_F (HistoryTest, HeaderContainsVulnerabilityAll)
{
  g->vulnerability = VULN_ALL;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "All Vuln"));
}

TEST_F (HistoryTest, HeaderNoTrumpContract)
{
  g->contract_level = 3;
  g->trump = NO_TRUMP;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "3NT"));
}

/* ─── Initial hands snapshot tests ───────────────────────────────────────────
 */

TEST_F (HistoryTest, InitialHandsContainsAllFourDirections)
{
  std::string out = capture (g);
  // Direction names appear as standalone labels (not "Hand North:")
  EXPECT_TRUE (contains (out, "\nNorth\n")) << "North label missing";
  EXPECT_TRUE (contains (out, "\nEast\n")) << "East label missing";
  EXPECT_TRUE (contains (out, "\nSouth\n")) << "South label missing";
  EXPECT_TRUE (contains (out, "\nWest\n")) << "West label missing";
}

TEST_F (HistoryTest, InitialHandsContainsVulnerability)
{
  g->vulnerability = VULN_EW;
  EXPECT_TRUE (contains (capture (g), "Vulnerability: EW Vuln"));
}

TEST_F (HistoryTest, InitialHandsContainsDealer)
{
  g->dealer = WEST;
  EXPECT_TRUE (contains (capture (g), "Dealer: West"));
}

TEST_F (HistoryTest, InitialHandsUsesValueSuitFormat)
{
  // Suit lines: " S: A K Q..." (values space-separated, no suit suffix)
  // Not ValueSuit tokens like "AS" or "KS"
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, " S:")) << "No spade suit line found";
  EXPECT_TRUE (contains (out, " H:")) << "No heart suit line found";
  EXPECT_TRUE (contains (out, " D:")) << "No diamond suit line found";
  EXPECT_TRUE (contains (out, " C:")) << "No club suit line found";
}

TEST_F (HistoryTest, InitialHandsEmptySuitShowsUnderscore)
{
  // Give North ONLY spades — H/D/C should show ___
  hand_init (&g->player_list[NORTH].hand);
  player_add_card (&g->player_list[NORTH], card_create (SPADE, ACE));
  std::string out = capture (g);
  // North's H, D, C should all show ___
  // Find North's section and check it contains ___
  auto north_pos = out.find ("\nNorth\n");
  auto east_pos = out.find ("\nEast\n");
  ASSERT_NE (north_pos, std::string::npos);
  ASSERT_NE (east_pos, std::string::npos);
  std::string north_section = out.substr (north_pos, east_pos - north_pos);
  EXPECT_TRUE (north_section.find ("___") != std::string::npos)
      << "Empty suit should show ___ in North section:\n"
      << north_section;
}

TEST_F (HistoryTest, InitialHandsHas52Cards)
{
  std::string out = capture (g);
  // Count value tokens in suit lines " S: A K Q..." across all 4 hands.
  // Each hand has 13 cards → total 52 value tokens.
  int card_count = 0;
  std::istringstream iss (out);
  std::string line;
  while (std::getline (iss, line))
    if (line.size () >= 3 && line[0] == ' '
        && (line[1] == 'S' || line[1] == 'H' || line[1] == 'D'
            || line[1] == 'C')
        && line[2] == ':')
      {
        std::istringstream tokens (line.substr (3));
        std::string tok;
        while (tokens >> tok)
          if (tok != "___")
            card_count++;
      }
  EXPECT_EQ (card_count, 52)
      << "Expected 52 cards across 4 hands, got " << card_count;
}

TEST_F (HistoryTest, InitialHandsNorthBeforeEast)
{
  std::string out = capture (g);
  EXPECT_LT (out.find ("\nNorth\n"), out.find ("\nEast\n"))
      << "North should appear before East";
}

/* ─── Play section tests
 * ──────────────────────────────────────────────────────
 */

TEST_F (HistoryTest, NoPlaySectionWhenNoTricksPlayed)
{
  // played_trick_count = 0 → no Lead line and no Trick lines
  std::string out = capture (g);
  EXPECT_FALSE (contains (out, "Lead:"));
  EXPECT_FALSE (contains (out, "Trick 1:"));
}

TEST_F (HistoryTest, PlaySectionContainsLeadWithPlayerInitial)
{
  // Lead format: "Lead: W:SK" (not "Lead: S K" with spaces)
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.cards[NORTH] = card_create (HEART, ACE);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  // Lead should be "Lead: N:AH" (North played first)
  EXPECT_TRUE (contains (out, "Lead: N:AH")) << "Expected 'Lead: N:AH', got:\n"
                                             << out;
}

TEST_F (HistoryTest, PlaySectionContainsTrickLine)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.cards[NORTH] = card_create (HEART, ACE);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "Trick 1:")) << "'Trick 1:' line missing;\n"
                                           << out;
}

TEST_F (HistoryTest, TrickLineContainsPlayerInitialAndCard)
{
  // Expect "N:AH" format in trick line (not "North: AH;")
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.cards[NORTH] = card_create (SPADE, KING);
  pt.cards[EAST] = card_create (SPADE, TWO);
  pt.cards[SOUTH] = card_create (SPADE, THREE);
  pt.cards[WEST] = card_create (SPADE, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "N:KS")) << "Expected 'N:KS' in trick line\n"
                                       << out;
  EXPECT_TRUE (contains (out, "E:2S")) << "Expected 'E:2S' in trick line\n"
                                       << out;
  EXPECT_TRUE (contains (out, "S:3S")) << "Expected 'S:3S' in trick line\n"
                                       << out;
  EXPECT_TRUE (contains (out, "W:4S")) << "Expected 'W:4S' in trick line\n"
                                       << out;
}

TEST_F (HistoryTest, TenRenderedAsTwoChars)
{
  // "10" should appear as-is, not "T" or something else
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.cards[NORTH] = card_create (HEART, TEN);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "N:10H")) << "TEN should be '10': got\n" << out;
}

TEST_F (HistoryTest, LeadCardIsFirstCardOfFirstTrick)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.cards[NORTH] = card_create (SPADE, KING);
  pt.cards[EAST] = card_create (SPADE, TWO);
  pt.cards[SOUTH] = card_create (SPADE, THREE);
  pt.cards[WEST] = card_create (SPADE, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "Lead: N:KS")) << "Expected 'Lead: N:KS', got:\n"
                                             << out;
}

/* ─── Bidding section tests ────────────────────────────────────────────────
 */

TEST_F (HistoryTest, NoBiddingSectionWhenNoBids)
{
  // bid_count = 0 → no bidding section
  EXPECT_FALSE (contains (capture (g), "Pass"));
}

TEST_F (HistoryTest, BiddingContainsPass)
{
  g->bid_count = 4;
  g->bids[0] = { NORTH, BID_CALL, 1, HEART };
  g->bids[1] = { EAST, BID_PASS, 0, NO_TRUMP };
  g->bids[2] = { SOUTH, BID_CALL, 2, HEART };
  g->bids[3] = { WEST, BID_PASS, 0, NO_TRUMP };

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "Pass")) << "'Pass' not found in bidding\n"
                                       << out;
}

TEST_F (HistoryTest, BiddingContainsDoubleX)
{
  g->bid_count = 2;
  g->bids[0] = { NORTH, BID_CALL, 1, HEART };
  g->bids[1] = { EAST, BID_DOUBLE, 0, NO_TRUMP };

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "East: X;")) << "Double 'X' not found\n" << out;
}

TEST_F (HistoryTest, BiddingContainsRedoubleXX)
{
  g->bid_count = 3;
  g->bids[0] = { NORTH, BID_CALL, 1, HEART };
  g->bids[1] = { EAST, BID_DOUBLE, 0, NO_TRUMP };
  g->bids[2] = { SOUTH, BID_REDOUBLE, 0, NO_TRUMP };

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "South: XX;")) << "Redouble 'XX' not found\n"
                                             << out;
}

TEST_F (HistoryTest, BiddingContractNT)
{
  g->bid_count = 1;
  g->bids[0] = { NORTH, BID_CALL, 3, NO_TRUMP };

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "North: 3NT;")) << "'3NT' not found\n" << out;
}

/* ─── Final score tests ──────────────────────────────────────────────────────
 */

TEST_F (HistoryTest, NoFinalScoreWhenNotFinished)
{
  g->phase = PHASE_PLAY;
  EXPECT_FALSE (contains (capture (g), "Final score:"));
}

TEST_F (HistoryTest, FinalScoreAppearsWhenFinished)
{
  g->phase = PHASE_FINISHED;
  g->player_list[NORTH].tricks_won = 7;
  g->player_list[SOUTH].tricks_won = 3;
  g->player_list[EAST].tricks_won = 2;
  g->player_list[WEST].tricks_won = 1;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "Final score:"));
}

TEST_F (HistoryTest, FinalScoreNS)
{
  g->phase = PHASE_FINISHED;
  g->player_list[NORTH].tricks_won = 7;
  g->player_list[SOUTH].tricks_won = 3; // NS total = 10
  g->player_list[EAST].tricks_won = 2;
  g->player_list[WEST].tricks_won = 1; // EW total = 3

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "North/South=10")) << "NS score incorrect:\n"
                                                 << out;
  EXPECT_TRUE (contains (out, "East/West=3")) << "EW score incorrect:\n"
                                              << out;
}

TEST_F (HistoryTest, FinalScoreAfterNorthAndSouth)
{
  g->phase = PHASE_FINISHED;
  std::string out = capture (g);
  size_t south_pos = out.find ("South");
  size_t score_pos = out.find ("Final score:");
  ASSERT_NE (south_pos, std::string::npos);
  ASSERT_NE (score_pos, std::string::npos);
  EXPECT_GT (score_pos, south_pos)
      << "Final score should appear after South section";
}
