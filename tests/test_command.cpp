#include <gtest/gtest.h>

extern "C" {
#include "core/game.h"
#include "ui/cli/command.h"
#include "utils/utils.h"
}

// ============================================================================
// Command Basic Lifecycle Tests (new, help, shuffle, hint)
// ============================================================================

TEST(CommandTest, Lifecycle) {
    game_t *game = nullptr;
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"TestGame";

    EXPECT_EQ(cmd_new(1, nullptr, &game, &config), 0);
    ASSERT_NE(game, nullptr);
    // A fresh game starts in bidding phase with no bids and North to play
    EXPECT_EQ(game->phase, PHASE_BIDDING);
    EXPECT_EQ(game->bid_count, 0);
    EXPECT_EQ(game->current_player, NORTH);

    // Re-new (covers the "game != nullptr" free path)
    EXPECT_EQ(cmd_new(1, nullptr, &game, &config), 0);
    ASSERT_NE(game, nullptr);

    EXPECT_EQ(cmd_help(1, nullptr, &game, &config), 0);
    EXPECT_EQ(cmd_shuffle(1, nullptr, &game, &config), 0);
    // After shuffle each player should have exactly 13 cards
    for (int i = 0; i < 4; i++)
        EXPECT_EQ(hand_count(&game->player_list[i].hand), 13);

    EXPECT_EQ(cmd_hint(1, nullptr, &game, &config), 0);

    game_free(game);
}

// ============================================================================
// Command Persistence Tests (save, load)
// ============================================================================

TEST(CommandTest, Persistence) {
    game_t *game = game_new();
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"TestGame";
    const char *save_path = "/tmp/cmd_test_save.brg";
    char *argv_valid[] = {(char *)"cmd", (char *)save_path, nullptr};
    char *argv_invalid[] = {(char *)"cmd", nullptr};

    // Deal so the game has a valid 52-card state that can round-trip
    game_deal(game);

    // Save — verify the file is actually created and non-empty
    EXPECT_EQ(cmd_save(2, argv_valid, &game, &config), 0);
    FILE *f = fopen(save_path, "r");
    ASSERT_NE(f, nullptr) << "cmd_save did not create the file";
    fseek(f, 0, SEEK_END);
    EXPECT_GT(ftell(f), 0) << "cmd_save wrote an empty file";
    fclose(f);

    // Wrong argc should be handled gracefully
    EXPECT_EQ(cmd_save(1, argv_invalid, &game, &config), 0);

    // Load the file back — game state should survive the round-trip
    int dealer_before = game->dealer;
    EXPECT_EQ(cmd_load(2, argv_valid, &game, &config), 0);
    EXPECT_EQ(game->dealer, dealer_before);

    // Wrong argc should be handled gracefully
    EXPECT_EQ(cmd_load(1, argv_invalid, &game, &config), 0);

    game_free(game);
}

// ============================================================================
// Command History Tests (undo, redo)
// ============================================================================

TEST(CommandTest, History) {
    game_t *game = game_new();
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"TestGame";
    char *argv_val[] = {(char *)"undo", (char *)"1", nullptr};
    char *argv_err[] = {(char *)"undo", (char *)"-1", nullptr};

    // Undo/redo on empty history should be handled without crash
    EXPECT_EQ(cmd_undo(1, nullptr, &game, &config), 0);
    EXPECT_EQ(cmd_redo(1, nullptr, &game, &config), 0);

    // Add a bid so there is something to undo
    bid_t bid = {NORTH, BID_PASS, 0, CLUB};
    ASSERT_TRUE(game_add_bid(game, bid));
    EXPECT_EQ(game->bid_count, 1);

    // Undo should remove the bid
    EXPECT_EQ(cmd_undo(2, argv_val, &game, &config), 0);
    EXPECT_EQ(game->bid_count, 0);

    // Redo should restore the bid
    EXPECT_EQ(cmd_redo(2, argv_val, &game, &config), 0);
    EXPECT_EQ(game->bid_count, 1);

    // Negative count should be handled gracefully
    EXPECT_EQ(cmd_undo(2, argv_err, &game, &config), 0);
    EXPECT_EQ(cmd_redo(2, argv_err, &game, &config), 0);

    game_free(game);
}

// ============================================================================
// Command Display Tests (show)
// ============================================================================

TEST(CommandTest, Show) {
    game_t *game = game_new();
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"TestGame";

    char *args[][2] = {{(char *)"show", (char *)"hand"},
                       {(char *)"show", (char *)"score"},
                       {(char *)"show", (char *)"history"},
                       {(char *)"show", (char *)"config"}};

    // Iterate through valid sub-commands
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(cmd_show(2, args[i], &game, &config), 0);
    }

    // Errors (argc and invalid option)
    char *err_argc[] = {(char *)"show", nullptr};
    char *err_opt[] = {(char *)"show", (char *)"unknown", nullptr};

    EXPECT_EQ(cmd_show(1, err_argc, &game, &config), 0);
    EXPECT_EQ(cmd_show(2, err_opt, &game, &config), 0);

    game_free(game);
}

// ============================================================================
// Command Configuration Tests (set)
// ============================================================================

TEST(CommandTest, Set) {
    game_t *game = nullptr;
    config_info_t config = {};
    config.game_name = (char *)"Test";

    // Using modifiable buffers to avoid Segfault with strtok
    char buf_debug[] = "debug=1";
    char buf_verb[] = "verbose=1";
    char buf_err[] = "invalid";

    char *argv_debug[] = {(char *)"set", buf_debug, nullptr};
    char *argv_verb[] = {(char *)"set", buf_verb, nullptr};
    char *argv_err[] = {(char *)"set", buf_err, nullptr};

    // Test successes
    EXPECT_EQ(cmd_set(2, argv_debug, &game, &config), 0);
    EXPECT_TRUE(config.settings.debug);

    EXPECT_EQ(cmd_set(2, argv_verb, &game, &config), 0);
    EXPECT_TRUE(config.verbose);

    // Test failures (argc and format)
    EXPECT_EQ(cmd_set(1, argv_debug, &game, &config), 0);
    EXPECT_EQ(cmd_set(2, argv_err, &game, &config), 0);
}

// ============================================================================
// Command Exit Tests (quit)
// ============================================================================

TEST(CommandTest, QuitLogic) {
    game_t *game = game_new();
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"TestGame";

    // Trick: Redirect stdin to a temporary file or pipe
    // so that fgets doesn't block and reads 'n' (No save)
    FILE *tmp = tmpfile();
    fputs("n\n", tmp);
    rewind(tmp);

    // Save the old stdin to restore it later
    FILE *old_stdin = stdin;
    stdin = tmp;

    // Now we can safely call cmd_quit
    // It should return -1 (your new exit code)
    EXPECT_EQ(cmd_quit(1, nullptr, &game, &config), -1);

    // Restoration
    stdin = old_stdin;
    fclose(tmp);

    // Note: cmd_quit no longer calls game_free if we answer 'n',
    // so we clean up ourselves for the test
    if (game) game_free(game);
}

TEST(CommandBranchTest, Hint_PhaseBranches) {
    game_t *game = game_new();
    config_info_t config = {};

    // Branch: Phase Bidding
    game->phase = PHASE_BIDDING;
    EXPECT_EQ(cmd_hint(1, nullptr, &game, &config), 0);

    // Branch: Phase Play
    game->phase = PHASE_PLAY;
    EXPECT_EQ(cmd_hint(1, nullptr, &game, &config), 0);

    game_free(game);
}

TEST(CommandBranchTest, Quit_NoSaveBranch) {
    game_t *game = game_new();
    config_info_t config = {};

    // Simulate 'n' for "Do you want to save?"
    FILE *tmp = tmpfile();
    fputs("n\n", tmp);
    rewind(tmp);
    FILE *old_stdin = stdin;
    stdin = tmp;

    EXPECT_EQ(cmd_quit(1, nullptr, &game, &config), -1);

    stdin = old_stdin;
    fclose(tmp);
    game_free(game);
}