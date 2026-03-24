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
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Test of a classic bid
  EXPECT_EQ (parse_bid ((char *)"1H", &level, &suit, &config), 1);
  EXPECT_EQ (level, 1);
  EXPECT_EQ (suit, HEART);

  // Test limits (Max level and No Trump)
  EXPECT_EQ (parse_bid ((char *)"7NT", &level, &suit, &config), 1);
  EXPECT_EQ (level, 7);
  EXPECT_EQ (suit, NO_TRUMP);

  // Test another color
  EXPECT_EQ (parse_bid ((char *)"4C", &level, &suit, &config), 1);
  EXPECT_EQ (level, 4);
  EXPECT_EQ (suit, CLUB);

  // More testing for coverage
  EXPECT_EQ (parse_bid ((char *)"1D", &level, &suit, &config), 1);
  EXPECT_EQ (suit, DIAMOND);
  EXPECT_EQ (parse_bid ((char *)"1S", &level, &suit, &config), 1);
  EXPECT_EQ (suit, SPADE);
}

TEST (ParseBid, InvalidBids)
{
  int level;
  color_t suit;
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Level out of bounds
  EXPECT_EQ (parse_bid ((char *)"8H", &level, &suit, &config), 0);
  EXPECT_EQ (parse_bid ((char *)"0S", &level, &suit, &config), 0);

  // Non-existent color
  EXPECT_EQ (parse_bid ((char *)"1Z", &level, &suit, &config), 0);

  // Inverted or incomplete format
  EXPECT_EQ (parse_bid ((char *)"H1", &level, &suit, &config), 0);
  EXPECT_EQ (parse_bid ((char *)"1", &level, &suit, &config), 0);
  EXPECT_EQ (parse_bid ((char *)"", &level, &suit, &config), 0);
}

TEST (ParseBid, CoverageFull)
{
  int level;
  color_t suit;
  config_info_t config_d = { false, true, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false }; // Debug ON

  // Cover success branches
  EXPECT_EQ (parse_bid ((char *)"1H", &level, &suit, &config_d), 1);
  EXPECT_EQ (parse_bid ((char *)"7NT", &level, &suit, &config_d), 1);

  // Cover "too short" branch
  EXPECT_EQ (parse_bid ((char *)"1", &level, &suit, &config_d), 0);

  // Cover "invalid level" branch
  EXPECT_EQ (parse_bid ((char *)"9H", &level, &suit, &config_d), 0);

  // Cover "invalid strain" branch
  EXPECT_EQ (parse_bid ((char *)"1Z", &level, &suit, &config_d), 0);
}

// ============================================================================
// parse_card Tests
// ============================================================================

TEST (ParseCard, ValidCards)
{
  card_t card;
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Test of a normal card
  EXPECT_EQ (parse_card ((char *)"2S", &card, &config), 1);
  EXPECT_EQ (card.value, 2);
  EXPECT_EQ (card.color, SPADE);

  // Test of a two-digit card (10)
  EXPECT_EQ (parse_card ((char *)"10D", &card, &config), 1);
  EXPECT_EQ (card.value, 10);
  EXPECT_EQ (card.color, DIAMOND);

  // Test heads (Ace, King, etc.)
  EXPECT_EQ (parse_card ((char *)"AH", &card, &config), 1);
  EXPECT_EQ (card.value, ACE);
  EXPECT_EQ (card.color, HEART);

  EXPECT_EQ (parse_card ((char *)"QC", &card, &config), 1);
  EXPECT_EQ (card.value, QUEEN);
  EXPECT_EQ (card.color, CLUB);

  EXPECT_EQ (parse_card ((char *)"JH", &card, &config), 1);
  EXPECT_EQ (card.value, JACK);
  EXPECT_EQ (parse_card ((char *)"KH", &card, &config), 1);
  EXPECT_EQ (card.value, KING);
}

TEST (ParseCard, InvalidCards)
{
  card_t card;
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Card that doesn't exist
  EXPECT_EQ (parse_card ((char *)"1H", &card, &config), 0);
  EXPECT_EQ (parse_card ((char *)"11S", &card, &config), 0);

  // Invalid color
  EXPECT_EQ (parse_card ((char *)"10X", &card, &config), 0);

  // Inversions or strings too short/long
  EXPECT_EQ (parse_card ((char *)"H10", &card, &config), 0);
  EXPECT_EQ (parse_card ((char *)"A", &card, &config), 0);
  EXPECT_EQ (parse_card ((char *)"100H", &card, &config), 0);
}

TEST (ParseCard, CoverageFull)
{
  card_t card;
  config_info_t config_d = { false, true, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false }; // Debug ON

  // Valid cases
  EXPECT_EQ (parse_card ((char *)"2S", &card, &config_d), 1);
  EXPECT_EQ (parse_card ((char *)"10D", &card, &config_d), 1);
  EXPECT_EQ (parse_card ((char *)"AH", &card, &config_d), 1);
  EXPECT_EQ (parse_card ((char *)"QC", &card, &config_d), 1);

  // Invalid length
  EXPECT_EQ (parse_card ((char *)"A", &card, &config_d), 0);
  EXPECT_EQ (parse_card ((char *)"100H", &card, &config_d), 0);

  // Invalid values
  EXPECT_EQ (parse_card ((char *)"1H", &card, &config_d), 0);
  EXPECT_EQ (parse_card ((char *)"ZH", &card, &config_d), 0);

  // Invalid suits
  EXPECT_EQ (parse_card ((char *)"10X", &card, &config_d), 0);
  EXPECT_EQ (parse_card ((char *)"2Z", &card, &config_d), 0);
}

// ============================================================================
// Tokenize Tests
// ============================================================================

TEST (ParsingTest, TokenizeSimple)
{
  // 1. Create a default config for the test
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char input[] = "bid 1H";
  char *argv[MAX_ARGS];
  const char *separators = " \n\r\t";

  // 2. Pass the config to the function
  int argc = tokenize (input, argv, separators, &config);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "bid");
  EXPECT_STREQ (argv[1], "1H");
  EXPECT_EQ (argv[2], nullptr);
}

TEST (ParsingTest, TokenizeComplexSpaces)
{
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char input[] = "   show    hand   ";
  char *argv[MAX_ARGS];
  const char *separators = " \n\r\t";

  int argc = tokenize (input, argv, separators, &config);

  ASSERT_EQ (argc, 2);
  EXPECT_STREQ (argv[0], "show");
  EXPECT_STREQ (argv[1], "hand");
}

TEST (ParsingTest, TokenizeCoverageAndModes)
{
  char *argv[MAX_ARGS];
  const char *separators = " \n\r\t";

  // Test Debug mode
  config_info_t config_d = { false, true, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char input_d[] = "set debug on";
  EXPECT_EQ (tokenize (input_d, argv, separators, &config_d), 3);

  // Test Verbose mode
  config_info_t config_v = { true, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char input_v[] = "show hand";
  EXPECT_EQ (tokenize (input_v, argv, separators, &config_v), 2);

  // Edge case: Empty string
  config_info_t config_n = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char input_e[] = "";
  EXPECT_EQ (tokenize (input_e, argv, separators, &config_n), 0);

  // Edge case: Null safety (if implemented in your code)
  EXPECT_EQ (tokenize (input_v, argv, separators, nullptr), 0);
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
  EXPECT_STREQ (color_to_string ((color_t)99), "NAN");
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

// ============================================================================
// print_hand and print_card Tests
// ============================================================================

TEST (DisplayTest, PrintHandAndCard)
{
  // Covers print_card and print_hand (Lines 132 to 157)
  card_t card = card_create (HEART, ACE);
  hand_t hand = { { 0 } };
  hand.suits[HEART] = (1 << (ACE - 2)) | (1 << (KING - 2));

  // We call the functions for coverage (we cannot easily ASSERT
  // stdout)
  print_card (card);
  print_hand (hand);
}

// ============================================================================
// init_symbols Tests
// ============================================================================

TEST (SystemTest, InitSymbolsCoverage)
{
  config_info_t config_v = { true, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };
  config_info_t config_s = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0, nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Covers init_symbols, support_utf8 and verbose logs (Lines 11 to 45)
  init_symbols (&config_v);
  init_symbols (&config_s);
}