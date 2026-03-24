#include <gtest/gtest.h>
#include <readline/history.h>
#include <readline/readline.h>

extern "C"
{
#include "core/game.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"
}

// ============================================================================
// Shell Execution Tests
// ============================================================================

TEST (ShellTest, ExecuteCommandDispatch)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"Test", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Test a known command
  char cmd_help[] = "help";
  EXPECT_EQ (execute_command (cmd_help, &game, &config), 0);

  // Test an unknown command
  char cmd_unknown[] = "foobar";
  EXPECT_EQ (execute_command (cmd_unknown, &game, &config), 0);

  game_free (game);
}

TEST (ShellTest, HandleGameActions)
{
  game_t *game = game_new (); // Default phase: BIDDING
  config_info_t config = { true, true, nullptr, 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Test Bid via execute_command (goes through handle_game_action)
  char bid_pass[] = "P";
  EXPECT_EQ (execute_command (bid_pass, &game, &config), 0);

  char bid_val[] = "1H";
  EXPECT_EQ (execute_command (bid_val, &game, &config), 0);

  game_free (game);
}

TEST (ShellTest, PlayPhaseCoverage)
{
  game_t *game = game_new ();
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // 1. Force the play phase
  game->phase = PHASE_PLAY;

  // 2. Inject the Ace of Spades
  card_t card = card_create (SPADE, ACE);
  player_t player = game->player_list[game->current_player];
  player_add_card (&player, card);

  // Access the current player's hand array for the Spade suit
  char card_valid[] = "AS";
  EXPECT_EQ (execute_command (card_valid, &game, &config),
             0); // Should return 0 (success)

  // 3. Test an invalid card (bad format)
  char card_invalid[] = "ZZ";
  EXPECT_EQ (execute_command (card_invalid, &game, &config),
             0); // Exits by Unknown Command or return -1

  game_free (game);
}

// ============================================================================
// Integration Test: Shell Session
// ============================================================================

TEST (ShellTest, LaunchCliSession)
{
  config_info_t config = { false, false, nullptr, 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // 1. Create a temporary file to simulate user input
  FILE *fake_input = tmpfile ();
  // Type "help", then "quit" to exit the loop cleanly
  // The "\n" is crucial for readline to validate the line
  fputs ("help\n", fake_input);
  fputs ("quit\nn\n",
         fake_input); // 'quit' then 'n' for the save prompt
  rewind (fake_input);

  // 2. Hijack standard input
  FILE *old_stdin = stdin;
  stdin = fake_input;

  // 3. Launch the shell
  // Since cmd_quit returns -1, launch_cli will stop after the 2nd command
  EXPECT_EQ (launch_cli (&config), 0);

  // 4. Cleanup
  stdin = old_stdin;
  fclose (fake_input);
}

// ============================================================================
// Shell Internals (History & Completion)
// ============================================================================

TEST (ShellInternalTest, HistoryAndGenerators)
{
  // Test search_in_history
  add_history ("help");
  add_history ("show hand");

  EXPECT_STREQ (search_in_history ("sh"), "show hand");
  EXPECT_EQ (search_in_history ("unknown"), nullptr);
  EXPECT_EQ (search_in_history (nullptr), nullptr);

  // Test command_generator (Simulate pressing Tab)
  // state 0 = start search, state 1 = next search
  char *res1 = command_generator ("hel", 0);
  EXPECT_STREQ (res1, "help");
  free (res1);

  char *res2 = command_generator ("hel", 1);
  EXPECT_EQ (res2, nullptr); // Pas d'autre commande en 'hel'

  // Test sub_command_generator
  char *sub1 = sub_command_generator ("han", 0);
  EXPECT_STREQ (sub1, "hand");
  free (sub1);
}

TEST (ShellInternalTest, CompletionCallback)
{
  // Test the auto-completion dispatcher
  // Simulate "sho" at the beginning of the line (start=0)
  char **matches = command_completion ("sho", 0, 3);
  ASSERT_NE (matches, nullptr);
  // Free matches (readline specific format)
  for (int i = 0; matches[i] != nullptr; i++)
    free (matches[i]);
  free (matches);
}