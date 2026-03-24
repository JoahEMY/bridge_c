#include <gtest/gtest.h>

extern "C"
{
#include "core/game.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"
}

// ============================================================================
// Command Basic Lifecycle Tests (new, help, shuffle, hint)
// ============================================================================

TEST (CommandTest, Lifecycle)
{
  game_t *game = nullptr;
  config_info_t config = { true, true, (char *)"TestGame", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Test New (covers initialization and game != NULL case)
  EXPECT_EQ (cmd_new (1, nullptr, &game, &config), 0);
  ASSERT_NE (game, nullptr);
  EXPECT_EQ (cmd_new (1, nullptr, &game, &config),
             0); // Re-new for free coverage

  // Test Help, Shuffle, Hint
  EXPECT_EQ (cmd_help (1, nullptr, &game, &config), 0);
  EXPECT_EQ (cmd_shuffle (1, nullptr, &game, &config), 0);
  EXPECT_EQ (cmd_hint (1, nullptr, &game, &config), 0);

  game_free (game);
}

// ============================================================================
// Command Persistence Tests (save, load)
// ============================================================================

TEST (CommandTest, Persistence)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"TestGame", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char *argv_valid[] = { (char *)"cmd", (char *)"test_save.brg", nullptr };
  char *argv_invalid[] = { (char *)"cmd", nullptr };

  // Test Save
  EXPECT_EQ (cmd_save (2, argv_valid, &game, &config), 0);
  EXPECT_EQ (cmd_save (1, argv_invalid, &game, &config), 0); // Erreur argc

  // Test Load
  EXPECT_EQ (cmd_load (2, argv_valid, &game, &config), 0);
  EXPECT_EQ (cmd_load (1, argv_invalid, &game, &config), 0); // Erreur argc

  game_free (game);
}

// ============================================================================
// Command History Tests (undo, redo)
// ============================================================================

TEST (CommandTest, History)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"TestGame", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };
  char *argv_val[] = { (char *)"undo", (char *)"1", nullptr };
  char *argv_err[] = { (char *)"undo", (char *)"-1", nullptr };

  // Testing direct calls and with arguments
  EXPECT_EQ (cmd_undo (1, nullptr, &game, &config), 0);
  EXPECT_EQ (cmd_redo (1, nullptr, &game, &config), 0);

  EXPECT_EQ (cmd_undo (2, argv_val, &game, &config), 0);
  EXPECT_EQ (cmd_redo (2, argv_val, &game, &config), 0);

  // Covers the error branch (undo_num <= 0)
  EXPECT_EQ (cmd_undo (2, argv_err, &game, &config), 0);
  EXPECT_EQ (cmd_redo (2, argv_err, &game, &config), 0);

  game_free (game);
}

// ============================================================================
// Command Display Tests (show)
// ============================================================================

TEST (CommandTest, Show)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"TestGame", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  char *args[][2] = { { (char *)"show", (char *)"hand" },
                      { (char *)"show", (char *)"score" },
                      { (char *)"show", (char *)"history" },
                      { (char *)"show", (char *)"config" } };

  // Iterate through valid sub-commands
  for (int i = 0; i < 4; i++)
    {
      EXPECT_EQ (cmd_show (2, args[i], &game, &config), 0);
    }

  // Errors (argc and invalid option)
  char *err_argc[] = { (char *)"show", nullptr };
  char *err_opt[] = { (char *)"show", (char *)"unknown", nullptr };

  EXPECT_EQ (cmd_show (1, err_argc, &game, &config), 0);
  EXPECT_EQ (cmd_show (2, err_opt, &game, &config), 0);

  game_free (game);
}

// ============================================================================
// Command Configuration Tests (set)
// ============================================================================

TEST (CommandTest, Set)
{
  game_t *game = nullptr;
  config_info_t config = { false, false, (char *)"Test", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Using modifiable buffers to avoid Segfault with strtok
  char buf_debug[] = "debug=1";
  char buf_verb[] = "verbose=1";
  char buf_err[] = "invalid";

  char *argv_debug[] = { (char *)"set", buf_debug, nullptr };
  char *argv_verb[] = { (char *)"set", buf_verb, nullptr };
  char *argv_err[] = { (char *)"set", buf_err, nullptr };

  // Test successes
  EXPECT_EQ (cmd_set (2, argv_debug, &game, &config), 0);
  EXPECT_TRUE (config.debug);

  EXPECT_EQ (cmd_set (2, argv_verb, &game, &config), 0);
  EXPECT_TRUE (config.verbose);

  // Test failures (argc and format)
  EXPECT_EQ (cmd_set (1, argv_debug, &game, &config), 0);
  EXPECT_EQ (cmd_set (2, argv_err, &game, &config), 0);
}

// ============================================================================
// Command Exit Tests (quit)
// ============================================================================

TEST (CommandTest, QuitLogic)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"TestGame", 0, false, 0, nullptr, 0, 0, 0 , nullptr, false, nullptr, 0, nullptr, 0, false, false };

  // Trick: Redirect stdin to a temporary file or pipe
  // so that fgets doesn't block and reads 'n' (No save)
  FILE *tmp = tmpfile ();
  fputs ("n\n", tmp);
  rewind (tmp);

  // Save the old stdin to restore it later
  FILE *old_stdin = stdin;
  stdin = tmp;

  // Now we can safely call cmd_quit
  // It should return -1 (your new exit code)
  EXPECT_EQ (cmd_quit (1, nullptr, &game, &config), -1);

  // Restoration
  stdin = old_stdin;
  fclose (tmp);

  // Note: cmd_quit no longer calls game_free if we answer 'n',
  // so we clean up ourselves for the test
  if (game)
    game_free (game);
}