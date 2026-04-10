#include <gtest/gtest.h>
#include <readline/history.h>
#include <readline/readline.h>

extern "C" {
#include "core/game.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "utils/utils.h"
}

// ============================================================================
// Shell Execution Tests
// ============================================================================

TEST(ShellTest, ExecuteCommandDispatch) {
    game_t *game = game_new();
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;
    config.game_name = (char *)"Test";

    // Test a known command
    char cmd_help[] = "help";
    EXPECT_EQ(execute_command(cmd_help, &game, &config), 0);

    // Test an unknown command
    char cmd_unknown[] = "foobar";
    EXPECT_EQ(execute_command(cmd_unknown, &game, &config), 0);

    game_free(game);
}

TEST(ShellTest, HandleGameActions) {
    game_t *game = game_new();  // Default phase: BIDDING
    config_info_t config = {};
    config.verbose = true;
    config.settings.debug = true;

    EXPECT_EQ(game->bid_count, 0);

    // Pass is always a valid first bid
    char bid_pass[] = "P";
    EXPECT_EQ(execute_command(bid_pass, &game, &config), 0);
    EXPECT_EQ(game->bid_count, 1);

    // 1H is a valid bid after a pass
    char bid_val[] = "1H";
    EXPECT_EQ(execute_command(bid_val, &game, &config), 0);
    EXPECT_EQ(game->bid_count, 2);

    game_free(game);
}

TEST(ShellTest, PlayPhaseCoverage) {
    game_t *game = game_new();
    config_info_t config = {};

    // Force play phase and add a club directly to the actual current player's
    // hand (NORTH). With an empty trick and no follow-suit obligation, any
    // card the player holds is legal to play.
    game->phase = PHASE_PLAY;
    card_t card = card_create(CLUB, ACE);
    hand_add_card(&game->player_list[game->current_player].hand, card);
    int hand_before = hand_count(&game->player_list[game->current_player].hand);

    char card_valid[] = "AC";
    EXPECT_EQ(execute_command(card_valid, &game, &config), 0);
    // The card should have been removed from hand
    EXPECT_LT(hand_count(&game->player_list[NORTH].hand), hand_before);

    // Invalid card format should be handled gracefully
    char card_invalid[] = "ZZ";
    EXPECT_EQ(execute_command(card_invalid, &game, &config), 0);

    game_free(game);
}

// ============================================================================
// Integration Test: Shell Session
// ============================================================================

TEST(ShellTest, LaunchCliSession) {
    config_info_t config = {};

    // 1. Create a temporary file to simulate user input
    FILE *fake_input = tmpfile();
    // Type "help", then "quit" to exit the loop cleanly
    // The "\n" is crucial for readline to validate the line
    fputs("help\n", fake_input);
    fputs("quit\nn\n",
          fake_input);  // 'quit' then 'n' for the save prompt
    rewind(fake_input);

    // 2. Hijack standard input
    FILE *old_stdin = stdin;
    stdin = fake_input;

    game_t *game = game_new();

    // 3. Launch the shell
    // Since cmd_quit returns -1, launch_cli will stop after the 2nd command
    EXPECT_EQ(launch_cli(&config, game), 0);

    // 4. Cleanup
    stdin = old_stdin;
    fclose(fake_input);
    game_free(game);
}

// ============================================================================
// Shell Internals (History & Completion)
// ============================================================================

TEST(ShellInternalTest, HistoryAndGenerators) {
    // Test search_in_history
    add_history("help");
    add_history("show hand");

    EXPECT_STREQ(search_in_history("sh"), "show hand");
    EXPECT_EQ(search_in_history("unknown"), nullptr);
    EXPECT_EQ(search_in_history(nullptr), nullptr);

    // Test command_generator (Simulate pressing Tab)
    // state 0 = start search, state 1 = next search
    char *res1 = command_generator("hel", 0);
    EXPECT_STREQ(res1, "help");
    free(res1);

    char *res2 = command_generator("hel", 1);
    EXPECT_EQ(res2, nullptr);  // Pas d'autre commande en 'hel'

    // Test sub_command_generator
    char *sub1 = sub_command_generator("han", 0);
    EXPECT_STREQ(sub1, "hand");
    free(sub1);
}

TEST(ShellInternalTest, CompletionCallback) {
    // Simulate "sho" at the beginning of the line (start=0).
    // readline completion format: matches[0] = common prefix, matches[1..n] =
    // entries.
    char **matches = command_completion("sho", 0, 3);
    ASSERT_NE(matches, nullptr);
    // matches[0] is the completed string (readline puts the single match or
    // the common prefix there). It must start with "sho".
    ASSERT_NE(matches[0], nullptr);
    EXPECT_EQ(strncmp(matches[0], "sho", 3), 0);
    for (int i = 0; matches[i] != nullptr; i++) free(matches[i]);
    free(matches);
}

TEST(ShellBranchTest, HistorySearch_FailureBranches) {
    add_history("help");

    // Branch: Found
    EXPECT_STREQ(search_in_history((char *)"he"), "help");

    // Branch: Not found
    EXPECT_EQ(search_in_history((char *)"zzz"), nullptr);

    // Branch: Null input
    EXPECT_EQ(search_in_history(nullptr), nullptr);
}

TEST(ShellBranchTest, ExecuteCommand_BidVsCommand) {
    game_t *game = game_new();
    config_info_t config = {};

    // Branch: Unknown command (triggers potential bid parsing)
    char cmd_bid[] = "1S";
    EXPECT_EQ(execute_command(cmd_bid, &game, &config), 0);

    // Branch: Empty input (internal check)
    char cmd_empty[] = "";
    EXPECT_EQ(execute_command(cmd_empty, &game, &config), 0);

    game_free(game);
}