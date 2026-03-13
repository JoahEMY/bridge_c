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
  EXPECT_EQ (card.value, 2);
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

TEST (ParsingTest, TokenizeSimple)
{
  char input[] = "bid 1H";
  char *argv[MAX_ARGS];
  int argc = tokenize (input, argv);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "bid");
  EXPECT_STREQ (argv[1], "1H");
  EXPECT_EQ (argv[2], nullptr);
}

TEST (ParsingTest, TokenizeComplexSpaces)
{
  // Check multiple spaces and padding handling
  char input[] = "   show    hand   ";
  char *argv[MAX_ARGS];
  int argc = tokenize (input, argv);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "show");
  EXPECT_STREQ (argv[1], "hand");
}

// ============================================================================
// direction_to_string Tests
// ============================================================================

TEST (ToStringTest, DirectionMapping)
{
  EXPECT_STREQ (direction_to_string (NORTH), "NORTH");
  EXPECT_STREQ (direction_to_string (SOUTH), "SOUTH");
  EXPECT_STREQ (direction_to_string (EAST), "EAST");
  EXPECT_STREQ (direction_to_string (WEST), "WEST");

  // Invalid enum value safety check
  EXPECT_STREQ (direction_to_string ((direction_t)99), "NAN");
}

// ============================================================================
// color_to_string Tests
// ============================================================================

TEST (ToStringTest, ColorMapping)
{
  // Default characters (init_symbols not yet called)
  EXPECT_STREQ (color_to_string (HEART), "H");
  EXPECT_STREQ (color_to_string (SPADE), "S");
  EXPECT_STREQ (color_to_string (CLUB), "C");
  EXPECT_STREQ (color_to_string (DIAMOND), "D");
  EXPECT_STREQ (color_to_string (NO_TRUMP), "NT");
}

// ============================================================================
// value_to_string Tests
// ============================================================================

TEST (ToStringTest, ValueMapping)
{
  EXPECT_STREQ (value_to_string ((value_t)2), "2");
  EXPECT_STREQ (value_to_string ((value_t)10), "10");

  // Face cards
  EXPECT_STREQ (value_to_string (JACK), "J");
  EXPECT_STREQ (value_to_string (QUEEN), "Q");
  EXPECT_STREQ (value_to_string (KING), "K");
  EXPECT_STREQ (value_to_string (ACE), "A");

  // Out of range check
  EXPECT_STREQ (value_to_string ((value_t)15), "NAN");
}