#include <gtest/gtest.h>

extern "C"
{
#include "core/game.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"
}

// ============================================================================
// parse_bid Tests
// ============================================================================

TEST (ParseBid, ValidBids)
{
  int level;
  color_t suit;

  // Test of a classic bid
  EXPECT_EQ (parse_bid ((char *)"1H", &level, &suit), 1);
  EXPECT_EQ (level, 1);
  EXPECT_EQ (suit, HEART);

  // Test limits (Max level and No Trump)
  EXPECT_EQ (parse_bid ((char *)"7NT", &level, &suit), 1);
  EXPECT_EQ (level, 7);
  EXPECT_EQ (suit, NO_TRUMP);

  // Test another color
  EXPECT_EQ (parse_bid ((char *)"4C", &level, &suit), 1);
  EXPECT_EQ (level, 4);
  EXPECT_EQ (suit, CLUB);
}

TEST (ParseBid, InvalidBids)
{
  int level;
  color_t suit;

  // Level out of bounds
  EXPECT_EQ (parse_bid ((char *)"8H", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"0S", &level, &suit), 0);

  // Non-existent color
  EXPECT_EQ (parse_bid ((char *)"1Z", &level, &suit), 0);

  // Inverted or incomplete format
  EXPECT_EQ (parse_bid ((char *)"H1", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"1", &level, &suit), 0);
  EXPECT_EQ (parse_bid ((char *)"", &level, &suit), 0);
}

// ============================================================================
// parse_card Tests
// ============================================================================

TEST (ParseCard, ValidCards)
{
  card_t card;

  // Test of a normal card
  EXPECT_EQ (parse_card ((char *)"2S", &card), 1);
  EXPECT_EQ (card.value, 2); // 2
  EXPECT_EQ (card.color, SPADE);

  // Test of a two-digit card (10)
  EXPECT_EQ (parse_card ((char *)"10D", &card), 1);
  EXPECT_EQ (card.value, 10);
  EXPECT_EQ (card.color, DIAMOND);

  // Test heads (Ace, King, etc.)
  EXPECT_EQ (parse_card ((char *)"AH", &card), 1);
  EXPECT_EQ (card.value, ACE);
  EXPECT_EQ (card.color, HEART);

  EXPECT_EQ (parse_card ((char *)"QC", &card), 1);
  EXPECT_EQ (card.value, QUEEN);
  EXPECT_EQ (card.color, CLUB);
}

TEST (ParseCard, InvalidCards)
{
  card_t card;

  // Card that doesn't exist
  EXPECT_EQ (parse_card ((char *)"1H", &card), 0);
  EXPECT_EQ (parse_card ((char *)"11S", &card), 0);

  // Invalid color
  EXPECT_EQ (parse_card ((char *)"10X", &card), 0);

  // Inversions or strings too short/long
  EXPECT_EQ (parse_card ((char *)"H10", &card), 0);
  EXPECT_EQ (parse_card ((char *)"A", &card), 0);
  EXPECT_EQ (parse_card ((char *)"100H", &card), 0);
}

// ============================================================================
// Tokenize Tests
// ============================================================================

TEST (UtilsTest, TokenizeCheck)
{
  char input[]
      = "  show   hand  "; // Multiple spaces and leading/trailing spaces
  char *argv[MAX_ARGS];

  int argc = tokenize (input, argv);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "show");
  EXPECT_STREQ (argv[1], "hand");
  EXPECT_EQ (argv[2], nullptr); // Verify NULL sentinel
}