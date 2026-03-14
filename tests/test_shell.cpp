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
  config_info_t config = { true, true, (char *)"Test" };

  // Test d'une commande connue
  char cmd_help[] = "help";
  EXPECT_EQ (execute_command (cmd_help, &game, &config), 0);

  // Test d'une commande inconnue
  char cmd_unknown[] = "foobar";
  EXPECT_EQ (execute_command (cmd_unknown, &game, &config), 0);

  game_free (game);
}

TEST (ShellTest, HandleGameActions)
{
  game_t *game = game_new (); // Phase par défaut: BIDDING
  config_info_t config = { true, true, nullptr };

  // Test Enchère via execute_command (passe par handle_game_action)
  char bid_pass[] = "P";
  EXPECT_EQ (execute_command (bid_pass, &game, &config), 0);

  char bid_val[] = "1H";
  EXPECT_EQ (execute_command (bid_val, &game, &config), 0);

  game_free (game);
}

TEST (ShellTest, PlayPhaseCoverage)
{
  game_t *game = game_new ();
  config_info_t config = { false, false, nullptr };

  // 1. On force la phase de jeu
  game->phase = PHASE_PLAY;

  // 2. Injecter l'As de Pique
  card_t card = card_create (SPADE, ACE);
  player_t player = game->player_list[game->current_player];
  player_add_card (&player, card);

  // On accède au tableau de mains du joueur actuel pour la couleur Pique
  char card_valid[] = "AS";
  EXPECT_EQ (execute_command (card_valid, &game, &config),
             0); // Doit renvoyer 0 (succès)

  // 3. Test d'une carte invalide (mauvais format)
  char card_invalid[] = "ZZ";
  EXPECT_EQ (execute_command (card_invalid, &game, &config),
             0); // Sort par Unknown Command ou return -1

  game_free (game);
}

// ============================================================================
// Integration Test: Shell Session
// ============================================================================

TEST (ShellTest, LaunchCliSession)
{
  config_info_t config = { false, false, nullptr };

  // 1. On crée un fichier temporaire pour simuler l'entrée utilisateur
  FILE *fake_input = tmpfile ();
  // On tape "help", puis "quit" pour sortir de la boucle proprement
  // Le "\n" est crucial pour que readline valide la ligne
  fputs ("help\n", fake_input);
  fputs ("quit\nn\n",
         fake_input); // 'quit' puis 'n' pour la question de sauvegarde
  rewind (fake_input);

  // 2. On détourne l'entrée standard
  FILE *old_stdin = stdin;
  stdin = fake_input;

  // 3. On lance le shell
  // Comme cmd_quit renvoie -1, launch_cli va s'arrêter après la 2ème commande
  EXPECT_EQ (launch_cli (&config), 0);

  // 4. Nettoyage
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

  // Test command_generator (Simule l'appui sur Tab)
  // state 0 = début de recherche, state 1 = recherche suivante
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
  // On teste le dispatcher d'auto-complétion
  // On simule "sho" au début de la ligne (start=0)
  char **matches = command_completion ("sho", 0, 3);
  ASSERT_NE (matches, nullptr);
  // Libération des matches (format spécifique à readline)
  for (int i = 0; matches[i] != nullptr; i++)
    free (matches[i]);
  free (matches);
}