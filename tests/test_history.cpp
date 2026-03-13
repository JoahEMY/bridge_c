/**
 * @file test_history.cpp
 * @brief Tests for history_write() — F25 [history] section (14-line format)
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
    // Synchronize initial hands for drawing
    for(int i=0; i<4; i++) g->initial_hands[i] = g->player_list[i].hand;
  }

  void
  TearDown () override
  {
    game_free (g);
    remove (TMP);
  }
};

/* ─── Integrated 14-line Diagram tests ───────────────────────────────────────
 */

TEST_F (HistoryTest, DiagramContainsDealNumberAndContract)
{
  // --- Setup a FULL game state to show the complete history rendering ---
  
  // 1. Setup Bids
  g->bid_count = 6;
  g->bids[0] = { NORTH, BID_CALL, 1, HEART };
  g->bids[1] = { EAST, BID_PASS, 0, NO_TRUMP };
  g->bids[2] = { SOUTH, BID_CALL, 2, HEART };
  g->bids[3] = { WEST, BID_PASS, 0, NO_TRUMP };
  g->bids[4] = { NORTH, BID_CALL, 4, HEART };
  g->bids[5] = { EAST, BID_PASS, 0, NO_TRUMP };

  // 2. Setup Tricks
  g->played_trick_count = 2;
  
  played_trick_t &pt1 = g->played_tricks[0];
  pt1.leader = EAST;
  pt1.cards[EAST] = card_create (SPADE, TEN);
  pt1.cards[SOUTH] = card_create (SPADE, NINE);
  pt1.cards[WEST] = card_create (SPADE, TWO);
  pt1.cards[NORTH] = card_create (SPADE, JACK);
  pt1.winner = NORTH;

  played_trick_t &pt2 = g->played_tricks[1];
  pt2.leader = NORTH;
  pt2.cards[NORTH] = card_create (HEART, KING);
  pt2.cards[EAST] = card_create (HEART, TWO);
  pt2.cards[SOUTH] = card_create (HEART, FIVE);
  pt2.cards[WEST] = card_create (HEART, FOUR);
  pt2.winner = NORTH;

  // 3. Setup Score
  g->phase = PHASE_FINISHED;
  g->player_list[NORTH].tricks_won = 6;
  g->player_list[SOUTH].tricks_won = 4; // NS = 10
  g->player_list[EAST].tricks_won = 1;
  g->player_list[WEST].tricks_won = 2; // EW = 3
  
  // ------------------------------------------------------------------------

  std::string out = capture (g, 3);
  system("cp /tmp/bridge_test_history.txt /home/joah/Documents/fac/pdp/bridge-c/result.txt");
  EXPECT_TRUE (contains (out, "3. 4H")) << "Deal number and contract missing on line 1";
}

TEST_F (HistoryTest, DiagramContainsVulnerabilities)
{
  g->vulnerability = VULN_NS;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "NS Vuln")) << "Vulnerability missing on line 1";
}

TEST_F (HistoryTest, DiagramNoTrumpContract)
{
  g->contract_level = 3;
  g->trump = NO_TRUMP;
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "3NT"));
}

TEST_F (HistoryTest, DiagramContainsAllFourDirections)
{
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "North\n")) << "North label missing";
  EXPECT_TRUE (contains (out, "West")) << "West label missing";
  EXPECT_TRUE (contains (out, "East")) << "East label missing";
  EXPECT_TRUE (contains (out, "South\n")) << "South label missing";
}

TEST_F (HistoryTest, DiagramEmptySuitShowsUnderscoreSpaced)
{
  // Give North ONLY spades — H/D/C should show _ _ _ (spaced out)
  hand_init (&g->player_list[NORTH].hand);
  player_add_card (&g->player_list[NORTH], card_create (SPADE, ACE));
  g->initial_hands[NORTH] = g->player_list[NORTH].hand;
  
  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "H: _ _ _")) << "Empty suit should show '_ _ _' (spaced out)";
}

TEST_F (HistoryTest, DiagramHas52Cards)
{
  std::string out = capture (g);
  int card_count = 0;
  
  std::istringstream iss (out);
  std::string line;
  while (std::getline (iss, line)) {
    if (line.find("Trick") != std::string::npos || line.find("Lead:") != std::string::npos || (line.find(":") != std::string::npos && line.find(";") != std::string::npos)) {
      // Reached Bidding or Play section
      break;
    }
    
    // Check if line contains a suit marker
    if (line.find("S:") != std::string::npos || line.find("H:") != std::string::npos ||
        line.find("D:") != std::string::npos || line.find("C:") != std::string::npos)
      {
        std::istringstream tokens (line);
        std::string tok;
        while (tokens >> tok) {
          // Skip directional labels, suit prefixes, contract info, vulnerabilities
          if (tok.size() >= 2 && tok[1] == ':') continue; 
          if (tok == "_" || tok == "__" || tok == "___") continue;
          if (tok == "West" || tok == "East" || tok == "North" || tok == "South") continue;
          if (tok == "Vuln" || tok == "None" || tok == "NS" || tok == "EW" || tok == "All") continue;
          if (tok.find('.') != std::string::npos) continue; // "0." deal num
          if (tok.find('H') != std::string::npos && tok.size() == 2 && isdigit(tok[0])) continue; // Contract "4H"
          if (tok.find('S') != std::string::npos && tok.size() == 2 && isdigit(tok[0])) continue;
          if (tok.find('D') != std::string::npos && tok.size() == 2 && isdigit(tok[0])) continue;
          if (tok.find('C') != std::string::npos && tok.size() == 2 && isdigit(tok[0])) continue;
          if (tok.find("NT") != std::string::npos) continue;
          if (tok == "Pass") continue; // Contract pass
          
          card_count++;
        }
      }
  }
  EXPECT_EQ (card_count, 52) << "Expected 52 cards across 4 hands, got " << card_count;
}

/* ─── Play section tests ──────────────────────────────────────────────────────
 */

TEST_F (HistoryTest, NoPlaySectionWhenNoTricksPlayed)
{
  std::string out = capture (g);
  EXPECT_FALSE (contains (out, "Lead:"));
  EXPECT_FALSE (contains (out, "Trick 1:"));
}

TEST_F (HistoryTest, PlaySectionContainsLeadWithPlayerInitial)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.leader = NORTH;
  pt.cards[NORTH] = card_create (HEART, ACE);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  // Lead is now formatted as Lead: H A (color value, space separated)
  EXPECT_TRUE (contains (out, "Lead: H A")) << "Expected 'Lead: H A', got:\n"
                                             << out;
}

TEST_F (HistoryTest, PlaySectionContainsTrickLine)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.leader = NORTH;
  pt.cards[NORTH] = card_create (HEART, ACE);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "Trick 1:")) << "'Trick 1:' line missing;\n";
}

TEST_F (HistoryTest, TrickLineContainsPlayerInitialAndCard)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.leader = NORTH;
  pt.cards[NORTH] = card_create (SPADE, KING);
  pt.cards[EAST] = card_create (SPADE, TWO);
  pt.cards[SOUTH] = card_create (SPADE, THREE);
  pt.cards[WEST] = card_create (SPADE, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "N:KS"));
  EXPECT_TRUE (contains (out, "E:2S"));
  EXPECT_TRUE (contains (out, "S:3S"));
  EXPECT_TRUE (contains (out, "W:4S"));
}

TEST_F (HistoryTest, TenRenderedAsTwoChars)
{
  g->played_trick_count = 1;
  played_trick_t &pt = g->played_tricks[0];
  pt.leader = NORTH;
  pt.cards[NORTH] = card_create (HEART, TEN);
  pt.cards[EAST] = card_create (HEART, TWO);
  pt.cards[SOUTH] = card_create (HEART, THREE);
  pt.cards[WEST] = card_create (HEART, FOUR);
  pt.winner = NORTH;

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "N:10H")) << "TEN should be '10': got\n" << out;
}

/* ─── Bidding section tests ──────────────────────────────────────────────── */

TEST_F (HistoryTest, NoBiddingSectionWhenNoBids)
{
  EXPECT_FALSE (contains (capture (g), "P"));
}

TEST_F (HistoryTest, BiddingContainsPass)
{
  g->bid_count = 4;
  g->bids[0] = { NORTH, BID_CALL, 1, HEART };
  g->bids[1] = { EAST, BID_PASS, 0, NO_TRUMP };
  g->bids[2] = { SOUTH, BID_CALL, 2, HEART };
  g->bids[3] = { WEST, BID_PASS, 0, NO_TRUMP };

  std::string out = capture (g);
  EXPECT_TRUE (contains (out, "P;")) << "'P' not found in bidding\n"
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
  EXPECT_TRUE (contains (out, "East/West=3")) << "EW score incorrect:\n" << out;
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
