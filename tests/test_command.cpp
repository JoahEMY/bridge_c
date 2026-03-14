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
  config_info_t config = { true, true, (char *)"TestGame" };

  // Test New (couvre l'initialisation et le cas game != NULL)
  EXPECT_EQ (cmd_new (1, nullptr, &game, &config), 0);
  ASSERT_NE (game, nullptr);
  EXPECT_EQ (cmd_new (1, nullptr, &game, &config),
             0); // Re-new pour le coverage du free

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
  config_info_t config = { true, true, (char *)"TestGame" };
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
  config_info_t config = { true, true, (char *)"TestGame" };
  char *argv_val[] = { (char *)"undo", (char *)"1", nullptr };
  char *argv_err[] = { (char *)"undo", (char *)"-1", nullptr };

  // On teste les appels directs et avec arguments
  EXPECT_EQ (cmd_undo (1, nullptr, &game, &config), 0);
  EXPECT_EQ (cmd_redo (1, nullptr, &game, &config), 0);

  EXPECT_EQ (cmd_undo (2, argv_val, &game, &config), 0);
  EXPECT_EQ (cmd_redo (2, argv_val, &game, &config), 0);

  // Couvre la branche d'erreur (undo_num <= 0)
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
  config_info_t config = { true, true, (char *)"TestGame" };

  char *args[][2] = { { (char *)"show", (char *)"hand" },
                      { (char *)"show", (char *)"score" },
                      { (char *)"show", (char *)"history" },
                      { (char *)"show", (char *)"config" } };

  // Parcours des sous-commandes valides
  for (int i = 0; i < 4; i++)
    {
      EXPECT_EQ (cmd_show (2, args[i], &game, &config), 0);
    }

  // Erreurs (argc et option invalide)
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
  config_info_t config = { false, false, (char *)"Test" };

  // Utilisation de buffers modifiables pour éviter le Segfault avec strtok
  char buf_debug[] = "debug=1";
  char buf_verb[] = "verbose=1";
  char buf_err[] = "invalid";

  char *argv_debug[] = { (char *)"set", buf_debug, nullptr };
  char *argv_verb[] = { (char *)"set", buf_verb, nullptr };
  char *argv_err[] = { (char *)"set", buf_err, nullptr };

  // Test des succès
  EXPECT_EQ (cmd_set (2, argv_debug, &game, &config), 0);
  EXPECT_TRUE (config.debug);

  EXPECT_EQ (cmd_set (2, argv_verb, &game, &config), 0);
  EXPECT_TRUE (config.verbose);

  // Test des échecs (argc et format)
  EXPECT_EQ (cmd_set (1, argv_debug, &game, &config), 0);
  EXPECT_EQ (cmd_set (2, argv_err, &game, &config), 0);
}

// ============================================================================
// Command Exit Tests (quit)
// ============================================================================

TEST (CommandTest, QuitLogic)
{
  game_t *game = game_new ();
  config_info_t config = { true, true, (char *)"TestGame" };

  // Astuce : On redirige stdin vers un fichier temporaire ou un pipe
  // pour que fgets ne bloque pas et lise 'n' (No save)
  FILE *tmp = tmpfile ();
  fputs ("n\n", tmp);
  rewind (tmp);

  // Sauvegarde de l'ancien stdin pour le restaurer après
  FILE *old_stdin = stdin;
  stdin = tmp;

  // Maintenant on peut appeler cmd_quit en toute sécurité
  // Il doit retourner -1 (ton nouveau code de sortie)
  EXPECT_EQ (cmd_quit (1, nullptr, &game, &config), -1);

  // Restauration
  stdin = old_stdin;
  fclose (tmp);

  // Note : cmd_quit ne fait plus game_free si on répond 'n',
  // donc on nettoie nous-mêmes pour le test
  if (game)
    game_free (game);
}