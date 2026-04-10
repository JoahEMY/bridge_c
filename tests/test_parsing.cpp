#include <gtest/gtest.h>

extern "C" {
#include "core/game.h"
#include "ui/cli/command.h"
#include "utils/utils.h"
}

// ============================================================================
// parse_bid Tests
// ============================================================================

TEST(ParseBid, ValidBids) {
    int level;
    color_t suit;
    config_info_t config = {};

    // Test of a classic bid
    EXPECT_EQ(parse_bid((char *)"1H", &level, &suit, &config), 1);
    EXPECT_EQ(level, 1);
    EXPECT_EQ(suit, HEART);

    // Test limits (Max level and No Trump)
    EXPECT_EQ(parse_bid((char *)"7NT", &level, &suit, &config), 1);
    EXPECT_EQ(level, 7);
    EXPECT_EQ(suit, NO_TRUMP);

    // Test another color
    EXPECT_EQ(parse_bid((char *)"4C", &level, &suit, &config), 1);
    EXPECT_EQ(level, 4);
    EXPECT_EQ(suit, CLUB);

    // More testing for coverage
    EXPECT_EQ(parse_bid((char *)"1D", &level, &suit, &config), 1);
    EXPECT_EQ(suit, DIAMOND);
    EXPECT_EQ(parse_bid((char *)"1S", &level, &suit, &config), 1);
    EXPECT_EQ(suit, SPADE);
}

TEST(ParseBid, InvalidBids) {
    int level;
    color_t suit;
    config_info_t config = {};

    // Level out of bounds
    EXPECT_EQ(parse_bid((char *)"8H", &level, &suit, &config), 0);
    EXPECT_EQ(parse_bid((char *)"0S", &level, &suit, &config), 0);

    // Non-existent color
    EXPECT_EQ(parse_bid((char *)"1Z", &level, &suit, &config), 0);

    // Inverted or incomplete format
    EXPECT_EQ(parse_bid((char *)"H1", &level, &suit, &config), 0);
    EXPECT_EQ(parse_bid((char *)"1", &level, &suit, &config), 0);
    EXPECT_EQ(parse_bid((char *)"", &level, &suit, &config), 0);
}

TEST(ParseBid, DebugMode) {
    // Verifies that debug mode does not change parse results.
    int level;
    color_t suit;
    config_info_t config_d = {};
    config_d.settings.debug = true;

    EXPECT_EQ(parse_bid((char *)"3NT", &level, &suit, &config_d), 1);
    EXPECT_EQ(level, 3);
    EXPECT_EQ(suit, NO_TRUMP);
    EXPECT_EQ(parse_bid((char *)"9H", &level, &suit, &config_d), 0);
    EXPECT_EQ(parse_bid((char *)"1Z", &level, &suit, &config_d), 0);
}

// ============================================================================
// parse_card Tests
// ============================================================================

TEST(ParseCard, ValidCards) {
    card_t card;
    config_info_t config = {};

    // Test of a normal card
    EXPECT_EQ(parse_card((char *)"2S", &card, &config), 1);
    EXPECT_EQ(card.value, 2);
    EXPECT_EQ(card.color, SPADE);

    // Test of a two-digit card (10)
    EXPECT_EQ(parse_card((char *)"10D", &card, &config), 1);
    EXPECT_EQ(card.value, 10);
    EXPECT_EQ(card.color, DIAMOND);

    // Test heads (Ace, King, etc.)
    EXPECT_EQ(parse_card((char *)"AH", &card, &config), 1);
    EXPECT_EQ(card.value, ACE);
    EXPECT_EQ(card.color, HEART);

    EXPECT_EQ(parse_card((char *)"QC", &card, &config), 1);
    EXPECT_EQ(card.value, QUEEN);
    EXPECT_EQ(card.color, CLUB);

    EXPECT_EQ(parse_card((char *)"JH", &card, &config), 1);
    EXPECT_EQ(card.value, JACK);
    EXPECT_EQ(card.color, HEART);
    EXPECT_EQ(parse_card((char *)"KH", &card, &config), 1);
    EXPECT_EQ(card.value, KING);
    EXPECT_EQ(card.color, HEART);
}

TEST(ParseCard, InvalidCards) {
    card_t card;
    config_info_t config = {};

    // Card that doesn't exist
    EXPECT_EQ(parse_card((char *)"1H", &card, &config), 0);
    EXPECT_EQ(parse_card((char *)"11S", &card, &config), 0);

    // Invalid color
    EXPECT_EQ(parse_card((char *)"10X", &card, &config), 0);

    // Inversions or strings too short/long
    EXPECT_EQ(parse_card((char *)"H10", &card, &config), 0);
    EXPECT_EQ(parse_card((char *)"A", &card, &config), 0);
    EXPECT_EQ(parse_card((char *)"100H", &card, &config), 0);
}

TEST(ParseCard, DebugMode) {
    // Verifies that debug mode does not change parse results.
    card_t card;
    config_info_t config_d = {};
    config_d.settings.debug = true;

    EXPECT_EQ(parse_card((char *)"10D", &card, &config_d), 1);
    EXPECT_EQ(card.value, 10);
    EXPECT_EQ(card.color, DIAMOND);
    EXPECT_EQ(parse_card((char *)"ZH", &card, &config_d), 0);
    EXPECT_EQ(parse_card((char *)"10X", &card, &config_d), 0);
}

// ============================================================================
// Tokenize Tests
// ============================================================================

TEST(ParsingTest, TokenizeSimple) {
    // 1. Create a default config for the test
    config_info_t config = {};
    char input[] = "bid 1H";
    char *argv[MAX_ARGS];
    const char *separators = " \n\r\t";

    // 2. Pass the config to the function
    int argc = tokenize(input, argv, separators, &config);

    ASSERT_EQ(argc, 2);
    EXPECT_STREQ(argv[0], "bid");
    EXPECT_STREQ(argv[1], "1H");
    EXPECT_EQ(argv[2], nullptr);
}

TEST(ParsingTest, TokenizeComplexSpaces) {
    config_info_t config = {};
    char input[] = "   show    hand   ";
    char *argv[MAX_ARGS];
    const char *separators = " \n\r\t";

    int argc = tokenize(input, argv, separators, &config);

    ASSERT_EQ(argc, 2);
    EXPECT_STREQ(argv[0], "show");
    EXPECT_STREQ(argv[1], "hand");
}

TEST(ParsingTest, TokenizeCoverageAndModes) {
    char *argv[MAX_ARGS];
    const char *separators = " \n\r\t";

    // Test Debug mode
    config_info_t config_d = {};
    config_d.settings.debug = true;
    char input_d[] = "set debug on";
    EXPECT_EQ(tokenize(input_d, argv, separators, &config_d), 3);

    // Test Verbose mode
    config_info_t config_v = {};
    config_v.verbose = true;
    char input_v[] = "show hand";
    EXPECT_EQ(tokenize(input_v, argv, separators, &config_v), 2);

    // Edge case: Empty string
    config_info_t config_n = {};
    char input_e[] = "";
    EXPECT_EQ(tokenize(input_e, argv, separators, &config_n), 0);

    // Edge case: Null safety (if implemented in your code)
    EXPECT_EQ(tokenize(input_v, argv, separators, nullptr), 0);
}

// ============================================================================
// direction_to_string Tests
// ============================================================================

TEST(ToStringTest, DirectionMapping) {
    EXPECT_STREQ(direction_to_string(NORTH), "NORTH");
    EXPECT_STREQ(direction_to_string(SOUTH), "SOUTH");
    EXPECT_STREQ(direction_to_string(EAST), "EAST");
    EXPECT_STREQ(direction_to_string(WEST), "WEST");

    // Invalid enum value safety check
    EXPECT_STREQ(direction_to_string((direction_t)99), "NAN");
}

// ============================================================================
// color_to_string Tests
// ============================================================================

TEST(ToStringTest, ColorMapping) {
    // Default characters (init_symbols not yet called)
    EXPECT_STREQ(color_to_string(HEART), "H");
    EXPECT_STREQ(color_to_string(SPADE), "S");
    EXPECT_STREQ(color_to_string(CLUB), "C");
    EXPECT_STREQ(color_to_string(DIAMOND), "D");
    EXPECT_STREQ(color_to_string(NO_TRUMP), "NT");
    EXPECT_STREQ(color_to_string((color_t)99), "NAN");
}

// ============================================================================
// value_to_string Tests
// ============================================================================

TEST(ToStringTest, ValueMapping) {
    EXPECT_STREQ(value_to_string((value_t)2), "2");
    EXPECT_STREQ(value_to_string((value_t)10), "10");

    // Face cards
    EXPECT_STREQ(value_to_string(JACK), "J");
    EXPECT_STREQ(value_to_string(QUEEN), "Q");
    EXPECT_STREQ(value_to_string(KING), "K");
    EXPECT_STREQ(value_to_string(ACE), "A");

    // Out of range check
    EXPECT_STREQ(value_to_string((value_t)15), "NAN");
}

// ============================================================================
// print_hand and print_card Tests
// ============================================================================

TEST(DisplayTest, PrintHandAndCard) {
    // Crash guard: verifies print_card and print_hand do not abort.
    // stdout is not captured; correctness of the output format is
    // validated indirectly through value_to_string/color_to_string tests.
    card_t card = card_create(HEART, ACE);
    hand_t hand = {{0}};
    hand.suits[HEART] = (1 << (ACE - 2)) | (1 << (KING - 2));
    print_card(card);
    print_hand(hand);
}

// ============================================================================
// init_symbols Tests
// ============================================================================

TEST(SystemTest, InitSymbolsCoverage) {
    // Crash guard: verifies init_symbols does not abort in either verbose
    // or silent mode. Side effects (terminal symbol assignment) cannot be
    // portably asserted in a test environment.
    config_info_t config_v = {};
    config_v.verbose = true;
    config_info_t config_s = {};
    init_symbols(&config_v);
    init_symbols(&config_s);
}

// ============================================================================
// bid_to_string Tests
// ============================================================================

TEST(ToStringTest, BidMapping) {
    bid_t bid_pass = {SOUTH, BID_PASS, 0, NO_TRUMP};
    EXPECT_STREQ(bid_to_string(bid_pass), "PASS");

    bid_t bid_dbl = {SOUTH, BID_DOUBLE, 0, NO_TRUMP};
    EXPECT_STREQ(bid_to_string(bid_dbl), "DOUBLE");

    bid_t bid_rdbl = {SOUTH, BID_REDOUBLE, 0, NO_TRUMP};
    EXPECT_STREQ(bid_to_string(bid_rdbl), "REDOUBLE");
}

// ============================================================================
// get_suit_full_name Tests
// ============================================================================

TEST(ToStringTest, SuitFullNameMapping) {
    EXPECT_STREQ(get_suit_full_name(CLUB), "club");
    EXPECT_STREQ(get_suit_full_name(DIAMOND), "diamond");
    EXPECT_STREQ(get_suit_full_name(HEART), "heart");
    EXPECT_STREQ(get_suit_full_name(SPADE), "spade");
    EXPECT_STREQ(get_suit_full_name((color_t)99),
                 "NAN");  // Invalid boundary test
}

// ============================================================================
// parse_join_address Tests
// ============================================================================

TEST(NetworkUtilsTest, ParseJoinAddress_WithPort) {
    config_info_t config = {};
    parse_join_address("192.168.1.10:8080", &config);

    EXPECT_STREQ(config.server_addr, "192.168.1.10");
    EXPECT_EQ(config.server_port, 8080);

    // Clean up memory allocated by g_strdup
    g_free(config.server_addr);
}

TEST(NetworkUtilsTest, ParseJoinAddress_WithoutPort) {
    config_info_t config = {};
    parse_join_address("localhost", &config);

    EXPECT_STREQ(config.server_addr, "localhost");
    EXPECT_EQ(config.server_port, 12345);  // Default fallback port

    // Clean up memory allocated by g_strdup
    g_free(config.server_addr);
}

// ============================================================================
// get_relative_position Tests
// ============================================================================

TEST(RelativePositionTest, CalculateRelativePosition) {
    // Scenario 1: I am SOUTH (Absolute 2)
    EXPECT_EQ(get_relative_position(SOUTH, SOUTH), SOUTH);  // Me (Relative 2)
    EXPECT_EQ(get_relative_position(NORTH, SOUTH),
              NORTH);  // Partner (Relative 0)
    EXPECT_EQ(get_relative_position(WEST, SOUTH), WEST);  // Left (Relative 3)
    EXPECT_EQ(get_relative_position(EAST, SOUTH), EAST);  // Right (Relative 1)

    // Scenario 2: I am EAST (Absolute 1)
    // The relative view forces my seat to behave as SOUTH(2)
    EXPECT_EQ(get_relative_position(EAST, EAST), SOUTH);
    EXPECT_EQ(get_relative_position(WEST, EAST), NORTH);
    EXPECT_EQ(get_relative_position(NORTH, EAST), EAST);
    EXPECT_EQ(get_relative_position(SOUTH, EAST), WEST);
}

// ============================================================================
// relative_direction_to_string Tests
// ============================================================================

TEST(ToStringTest, RelativeDirectionString) {
    EXPECT_STREQ(relative_direction_to_string(NORTH), "NORD (Partenaire)");
    EXPECT_STREQ(relative_direction_to_string(EAST), "EST (Droite)");
    EXPECT_STREQ(relative_direction_to_string(SOUTH), "SOUTH (Moi)");
    EXPECT_STREQ(relative_direction_to_string(WEST), "OUEST (Gauche)");
    EXPECT_STREQ(relative_direction_to_string((direction_t)99), "Inconnu");
}

// ============================================================================
// get_card_list_from_hand Tests
// ============================================================================

TEST(GUIUtilsTest, GetCardListFromHand) {
    hand_t hand = {{0}};
    config_info_t config = {};

    // Insert 2 of Clubs and Ace of Spades directly into the bitboards
    hand.suits[CLUB] |= (1 << (TWO - 2));
    hand.suits[SPADE] |= (1 << (ACE - 2));

    card_t *card_list = get_card_list_from_hand(hand, &config);
    ASSERT_NE(card_list, nullptr);

    // The function iterates from CLUB to SPADE, and TWO to ACE
    EXPECT_EQ(card_list[0].color, CLUB);
    EXPECT_EQ(card_list[0].value, TWO);

    EXPECT_EQ(card_list[1].color, SPADE);
    EXPECT_EQ(card_list[1].value, ACE);

    // Clean up memory allocated by malloc
    free(card_list);
}

// ============================================================================
// GUI GTK Tests (Requires gtk_init() in the test runner)
// ============================================================================

// Note: To run this specific test, your test runner must initialize GTK using
// gtk_init() before calling RUN_ALL_TESTS(), otherwise GTK functions will
// segfault.
TEST(GUIUtilsTest, ClearContainer_DoesNotCrash) {
    // Only run if GTK is initialized
    if (!gtk_is_initialized()) {
        GTEST_SKIP() << "GTK is not initialized. Skipping GUI tests.";
    }

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *label1 = gtk_label_new("Test 1");
    GtkWidget *label2 = gtk_label_new("Test 2");

    gtk_box_append(GTK_BOX(box), label1);
    gtk_box_append(GTK_BOX(box), label2);

    // Verify children exist before clearing
    EXPECT_NE(gtk_widget_get_first_child(box), nullptr);

    clear_container(box);

    // Verify container is empty
    EXPECT_EQ(gtk_widget_get_first_child(box), nullptr);

    // We only unref the parent container, it handles its children (if any were
    // left)
    g_object_unref(box);
}