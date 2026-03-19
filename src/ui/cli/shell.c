#include "core/game.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

command_t command_table[] = {
  { "new", cmd_new,
    "new [ARGS] : Lance une nouvelle partie, si des arguments sont ajoutés il "
    "est possible de jouer contre une IA, de choisir sa couleur, etc." },
  { "help", cmd_help, "help [CMD] : Affiche l’aide du shell ou de ’CMD’." },
  { "quit", cmd_quit, "quit : Quitte le programme." },
  { "load", cmd_load, "load FILE : Charge une partie depuis un fichier." },
  { "save", cmd_save, "save FILE : Sauvegarde la partie en cours." },
  { "shuffle", cmd_shuffle, "shuffle : Mélange les cartes du jeu." },
  { "hint", cmd_hint, "hint : Affiche un conseil pour le coup à jouer." },
  { "undo", cmd_undo, "undo [N] : Annule le dernier coup joué (ou les N)." },
  { "redo", cmd_redo, "redo [N] : Rejoue le dernier coup annulé (ou les N)." },
  { "show", cmd_show,
    "show hand : Affiche la main actuelle du joueur.\n"
    "show score : Affiche le score actuel des joueurs.\n"
    "show history : Affiche l’historique des coups joués.\n"
    "show configuration : Affiche la configuration." },
  { "set", cmd_set,
    "set PARAM=VALUE : Change la configuration courante, par exemple : ’set "
    "debug = true’." },
  { NULL, NULL, NULL } // Marquage de fin
};

int
cmd_new (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;

  fprintf (stdout, "new game started !\n");

  if (*game != NULL)
    {
      game_free (*game);
    }

  *game = game_new ();

  return 0;
}

int
cmd_help (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;
  (void)game;

  for (int i = 0; command_table[i].description != NULL; i++)
    {
      fprintf (stdout, "%s\n", command_table[i].description);
    }

  return 0;
}

int
cmd_quit (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;

  char input[32];
  fprintf (stdout, "Save the game before quitting ? [y/N] ");
  fflush (stdout);

  if (fgets (input, sizeof (input), stdin) != NULL)
    {
      char choice = tolower (input[0]);
      if (choice == 'y')
        {
          char filepath[256];
          int success = 0;

          while (!success)
            {
              printf ("Enter save file path: ");
              fflush (stdout);
              if (fgets (filepath, sizeof (filepath), stdin) == NULL)
                {
                  break;
                }
              filepath[strcspn (filepath, "\n")] = '\0';
              if (game_save (*game, filepath) == 0)
                {
                  success = 1;
                }
              else
                {
                  fprintf (stderr, "ERROR: could not save to %s\n", filepath);
                  fprintf (stdout, "Do you want to try again ? [y/N] ");

                  if (fgets (input, sizeof (input), stdin) != NULL)
                    {
                      char choice = tolower (input[0]);
                      if (choice != 'y')
                        {
                          break;
                        }
                    }
                }
            }
          game_free (*game);
        }
    }
  exit (0);
}

int
cmd_load (int argc, char **argv, game_t **game)
{
  if (argc != 2)
    {
      fprintf (stderr, "ERROR : %d argument given (2 expected)\n", argc);
      return 0;
    }

  if (*game != NULL)
    {
      game_free (*game);
    }

  fprintf (stdout, "%s\n", argv[0]);
  *game = game_load (argv[1]);

  return 0;
}

int
cmd_save (int argc, char **argv, game_t **game)
{
  if (argc != 2)
    {
      fprintf (stderr, "ERROR : %d argument given (2 expected)\n", argc);
      return 0;
    }

  fprintf (stdout, "%s\n", argv[0]);

  return game_save (*game, argv[1]);
}

int
cmd_shuffle (int argc, char **argv, game_t **game)
{
  (void)argc;
  fprintf (stdout, "%s\n", argv[0]);
  game_deal (*game);
  return 0;
}

// TODO
int
cmd_hint (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)game;
  fprintf (stdout, "%s\n", argv[0]);
  return 0;
}

int
cmd_undo (int argc, char **argv, game_t **game)
{
  fprintf (stdout, "%s\n", argv[0]);

  int undo_num;

  if (argc == 1)
    {
      undo_num = 1;
    }
  else
    {
      undo_num = atoi (argv[1]);

      if (undo_num <= 0)
        {
          fprintf (stderr, "ERROR : invalid number of undo\n");
        }
    }

  game_t *game_copy = *game;

  for (int i = 0; i < undo_num; i++)
    {
      if (game_undo (&game_copy) != 0)
        {
          fprintf (stderr, "ERROR : something went wrong in the undo\n");
          break;
        }
    }
  *game = game_copy;
  return 0;
}

int
cmd_redo (int argc, char **argv, game_t **game)
{
  fprintf (stdout, "%s\n", argv[0]);

  int redo_num;

  if (argc == 1)
    {
      redo_num = 1;
    }
  else
    {
      redo_num = atoi (argv[1]);

      if (redo_num <= 0)
        {
          fprintf (stderr, "ERROR : invalid number of redo\n");
        }
    }

  game_t *game_copy = *game;

  for (int i = 0; i < redo_num; i++)
    {
      if (game_redo (&game_copy) != 0)
        {
          fprintf (stderr, "ERROR : something went wrong in the redo\n");
          break;
        }
    }
  *game = game_copy;
  return 0;
}

command_t sub_cmds[] = { { "hand", show_hand, NULL },
                         { "score", show_score, NULL },
                         { "history", show_history, NULL },
                         { "config", show_config, NULL },
                         { NULL, NULL, NULL } };

// WIP
int
show_hand (int argc, char **argv, game_t **game)
{
  // pour l'instant affiche la main du joueur actuel
  (void)argc;
  (void)argv;
  fprintf (stdout, "current player hand :\n");
  print_hand (*game_get_hand (*game, game_get_current_player (*game)));
  printf ("trump is %s \n", color_to_string ((*game)->trump));
  return 0;
}

int
show_score (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;
  fprintf (stdout, "current scores are :\n");
  fprintf (stdout, "NORTH : %d\n", (*game)->player_list[NORTH].tricks_won);
  fprintf (stdout, "EAST : %d\n", (*game)->player_list[EAST].tricks_won);
  fprintf (stdout, "SOUTH : %d\n", (*game)->player_list[SOUTH].tricks_won);
  fprintf (stdout, "WEST : %d\n", (*game)->player_list[WEST].tricks_won);
  return 0;
}

// TODO
int
show_history (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;
  (void)game;
  return 0;
}

// TODO
int
show_config (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)argv;
  (void)game;
  return 0;
}

int
cmd_show (int argc, char **argv, game_t **game)
{
  if (argc != 2)
    {
      fprintf (stderr, "Usage: show [hand|score|history|configuration]\n");
      return 0;
    }

  for (int i = 0; sub_cmds[i].name != NULL; i++)
    {
      if (strcmp (argv[1], sub_cmds[i].name) == 0)
        {
          sub_cmds[i].function (argc, argv, game);
          return 0;
        }
    }

  fprintf (stderr, "Error: '%s' is not a valid show option.\n", argv[1]);
  return 0;

  return 0;
}

// TODO
int
cmd_set (int argc, char **argv, game_t **game)
{
  (void)argc;
  (void)game;
  fprintf (stdout, "%s\n", argv[0]);
  return 0;
}

int
execute_command (char *line, game_t **game)
{
  /* Early exit if the input line is empty or NULL */
  if (line == NULL)
    {
      return 0;
    }

  char *argv[MAX_ARGS];
  int argc = 0;

  /* Tokenize the input string using spaces and newlines as delimiters */
  char *separators = " \n";
  char *token = strtok (line, separators);

  while (token != NULL)
    {
      if (argc < MAX_ARGS - 1)
        {
          argv[argc++] = token;
        }
      else
        {
          fprintf (stderr, "ERROR: Too many arguments (max is %d)\n", MAX_ARGS);
          return 0;
        }
      token = strtok (NULL, separators);
    }

  /* Null-terminate the argument vector for safety */
  argv[argc] = NULL;

  /* 1. Check if the first argument matches a known command in the command table
   */
  for (int i = 0; command_table[i].name != NULL; i++)
    {
      if (strcmp (argv[0], command_table[i].name) == 0)
        {
          /* Execute the command's associated function */
          return command_table[i].function (argc, argv, game);
        }
    }

  /* 2. If it's not a command, try to parse it as a card play (e.g., "10H",
   * "AS") or a bid*/

  if ((*game)->phase == PHASE_BIDDING)
    {
      /* Case 1: The user wants to Pass */
      int bid_level;
      color_t bid_suit;
      if (strcmp (argv[0], "P") == 0 || strcmp (argv[0], "PASS") == 0)
        {
          bid_t bid = { game_get_current_player (*game), BID_PASS, 0, 0 };
          game_add_bid (*game, bid);
          return 0;
        }
      /* Case 2: The user wants to call a contract (e.g., "1H") */

      else if (parse_bid (argv[0], &bid_level, &bid_suit))
        {
          bid_t bid = { game_get_current_player (*game), BID_CALL, bid_level,
                        bid_suit };
          if (!game_add_bid (*game, bid))
            {
              fprintf (stderr, "ERROR: invalid bid\n");
            }
          else if ((bid_level >= (*game)->contract_level
                    && bid_suit > (*game)->trump)
                   || bid_level > (*game)->contract_level)
            {
              (*game)->contract_level = bid_level;
              (*game)->trump = bid_suit;
            }
          return 0;
        }
    }
  else if ((*game)->phase == PHASE_PLAY)
    {
      card_t played_card;
      if (parse_card (argv[0], &played_card))
        {
          /* Attempt to play the card for the current player */
          if (game_play_card (*game, game_get_current_player (*game),
                              played_card))
            {
              return 0; /* Move successful, continue shell loop */
            }
          else
            {
              fprintf (stderr, "ERROR: Invalid move\n");
              return 0;
            }
        }
    }

  /* 3. If neither a command nor a valid card format was found */
  fprintf (stderr,
           "ERROR: Unknown command '%s'. Type 'help' to see all supported "
           "commands.\n",
           argv[0]);

  return 0;
}

// WIP
int
launch_cli (config_info_t config)
{
  printf ("--- Bridge CLI Mode ---\n");
  printf ("Type 'help' for commands or 'exit' to quit.\n");

  char *line;
  int stop = 0;

  game_t *game;

  if (!config.game_name)
    {
      game = game_new ();
    }
  else
    {
      game = game_load (config.game_name);
    }

  while (!stop)
    {
      line = readline ("bridge> ");

      if (*line)
        {
          stop = execute_command (line, &game);
        }

      free (line);
    }

  return 0;
}