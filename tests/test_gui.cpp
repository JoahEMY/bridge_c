/**
 * @file test_gui.cpp
 * @brief Google Test — Maximum coverage of the GTK4 UI logic
 * * Note: To test GTK functions without a screen (in CI/CD), this file
 * initializes GTK in minimal mode. It focuses on data transformation functions,
 * resetting mechanisms, and widget hierarchy logic.
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

/* Inclusion of the actual C headers */
extern "C" {
#include "core/save.h"
#include "ui/gui/bidding_table.h"
#include "ui/gui/command.h"
#include "ui/gui/game_area.h"
#include "ui/gui/info_area.h"
#include "utils/utils.h"
}

/* ═══════════════════════════════════════════════════════════════════
 * GLOBAL HELPERS FOR TESTS
 * ═══════════════════════════════════════════════════════════════════ */

static game_t make_test_game() {
    game_t g;
    memset(&g, 0, sizeof(game_t));
    g.me_absolute = SOUTH;
    g.current_player = NORTH;
    g.dealer = NORTH;
    g.phase = PHASE_PLAY;
    g.bid_count = 0;
    g.played_trick_count = 0;

    // Distribute dummy cards to prevent segfaults in game_area
    for (int i = 0; i < 4; i++) {
        g.player_list[i].tricks_won = 0;
        hand_init(&g.player_list[i].hand);
        // Add one card per player
        hand_add_card(&g.player_list[i].hand, card_create(SPADE, ACE));
    }
    return g;
}

static config_info_t make_test_config() {
    config_info_t c;
    memset(&c, 0, sizeof(config_info_t));
    c.verbose = false;
    c.settings.debug = false;
    c.open_game = true;  // Simplifies card rendering logic during tests
    return c;
}

// Checks if a given widget possesses a specific CSS class
static bool widget_has_css_class(GtkWidget* widget, const char* class_name) {
    char** classes = gtk_widget_get_css_classes(widget);
    if (!classes) return false;

    bool found = false;
    for (int i = 0; classes[i] != NULL; i++) {
        if (g_strcmp0(classes[i], class_name) == 0) {
            found = true;
            break;
        }
    }
    g_strfreev(classes);
    return found;
}

// Counts the number of direct children of a widget (useful to verify
// grids/boxes)
static int count_widget_children(GtkWidget* widget) {
    int count = 0;
    for (GtkWidget* child = gtk_widget_get_first_child(widget); child != NULL;
         child = gtk_widget_get_next_sibling(child)) {
        count++;
    }
    return count;
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : command.c (Game state logic)
 * ═══════════════════════════════════════════════════════════════════ */

TEST(CommandTest, GameReset_RestoresInitialState) {
    game_t game = make_test_game();
    config_info_t config = make_test_config();
    game.played_trick_count = 5;
    game.bid_count = 3;

    game_reset(&game, &config);

    EXPECT_EQ(game.phase, PHASE_BIDDING);
    EXPECT_EQ(game.current_player, game.dealer);
    EXPECT_EQ(game.bid_count, 0);
    EXPECT_EQ(game.played_trick_count, 0);
    EXPECT_EQ(hand_count(&game.player_list[SOUTH].hand), 0);
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : info_area.c (Bidding history)
 * ═══════════════════════════════════════════════════════════════════ */

class InfoAreaTest : public ::testing::Test {
   protected:
    config_info_t config;
    void SetUp() override { config = make_test_config(); }
};

TEST_F(InfoAreaTest, BidHistoryItem_CSS_Classes) {
    // Spade
    GtkWidget* item1 =
        create_bid_history_item({SOUTH, BID_CALL, 3, SPADE}, &config);
    EXPECT_TRUE(widget_has_css_class(item1, "history-suit"));

    // No Trump
    GtkWidget* item2 =
        create_bid_history_item({NORTH, BID_CALL, 1, NO_TRUMP}, &config);
    EXPECT_TRUE(widget_has_css_class(item2, "history-nt"));

    // Double
    GtkWidget* item3 =
        create_bid_history_item({EAST, BID_DOUBLE, 0, UNKNOWN_SUIT}, &config);
    EXPECT_TRUE(widget_has_css_class(item3, "history-double"));
}

TEST_F(InfoAreaTest, SetBiddingHistoryColumns_FiltersCorrectPlayer) {
    game_t game = make_test_game();
    game.dealer = NORTH;  // N = 0, E = 1, S = 2, W = 3
    game.bid_count = 3;

    // Simulated bids: N, E, S
    game.bids[0] = {NORTH, BID_CALL, 1, SPADE};
    game.bids[1] = {EAST, BID_PASS, 0, UNKNOWN_SUIT};
    game.bids[2] = {SOUTH, BID_CALL, 2, HEART};

    // North's column should have 1 header + 1 bid = 2 children
    GtkWidget* col_north = set_bidding_history_columns(&game, NORTH, &config);
    EXPECT_EQ(count_widget_children(col_north), 2);

    // West's column should only have the header (0 bids) = 1 child
    GtkWidget* col_west = set_bidding_history_columns(&game, WEST, &config);
    EXPECT_EQ(count_widget_children(col_west), 1);
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : bidding_table.c (Bidding actions)
 * ═══════════════════════════════════════════════════════════════════ */

class BiddingTableTest : public ::testing::Test {
   protected:
    config_info_t config;
    void SetUp() override { config = make_test_config(); }
};

TEST_F(BiddingTableTest, UpdateVisibility_BasedOnPhase) {
    game_t game = make_test_game();
    GtkWidget* root_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget* normal_bid_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append(GTK_BOX(root_box), normal_bid_box);

    // TEST 1: Bidding phase -> Must be visible
    game.phase = PHASE_BIDDING;
    update_bidding_table(normal_bid_box, &game, &config);
    EXPECT_TRUE(gtk_widget_get_visible(root_box));

    // TEST 2: Play phase -> Must be hidden
    game.phase = PHASE_PLAY;
    update_bidding_table(normal_bid_box, &game, &config);
    EXPECT_FALSE(gtk_widget_get_visible(root_box));
}

TEST_F(BiddingTableTest, SpecialBidsRow_CreatesThreeButtons) {
    game_t game = make_test_game();
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    create_special_bids_row(&game, box, &config);

    // The main container should have 1 child (the horizontal special bids row)
    EXPECT_EQ(count_widget_children(box), 1);

    GtkWidget* special_row = gtk_widget_get_first_child(box);
    // This row must contain the 3 buttons (PASS, DOUBLE, REDOUBLE)
    EXPECT_EQ(count_widget_children(special_row), 3);
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : game_area.c (Game board)
 * ═══════════════════════════════════════════════════════════════════ */

class GameAreaTest : public ::testing::Test {
   protected:
    config_info_t config;
    void SetUp() override { config = make_test_config(); }
};

TEST_F(GameAreaTest, UpdateGameDisplay_PopulatesGrid) {
    game_t game = make_test_game();
    GtkWidget* grid = gtk_grid_new();

    // Populating the grid
    update_game_display(grid, &game, &config);

    // The grid must contain 5 elements: the center (trick) + the 4 hands
    EXPECT_EQ(count_widget_children(grid), 5);
}

TEST_F(GameAreaTest, SetFoldArea_CreatesCenterPile) {
    game_t game = make_test_game();
    GtkWidget* grid = gtk_grid_new();

    set_fold_area(grid, &game, &config);

    // There must be 1 central widget added
    EXPECT_EQ(count_widget_children(grid), 1);

    GtkWidget* center_pile = gtk_widget_get_first_child(grid);
    EXPECT_TRUE(widget_has_css_class(center_pile, "highlight-widget"));
}

/* ═══════════════════════════════════════════════════════════════════
 * MAIN
 * ═══════════════════════════════════════════════════════════════════ */

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);

    // Mandatory for all tests related to GtkWidgets
    gtk_init();

    return RUN_ALL_TESTS();
}