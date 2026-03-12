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
    "new [ARGS] : Starts a new game. Optional arguments allow playing "
    "against an AI, choosing color, etc." },
  { "help", cmd_help, "help [CMD] : Displays help for the shell or for 'CMD'." },
  { "quit", cmd_quit, "quit : Exits the program." },
  { "load", cmd_load, "load FILE : Loads a game from a file." },
  { "save", cmd_save, "save FILE : Saves the current game." },
  { "shuffle", cmd_shuffle, "shuffle : Shuffles the cards in the deck." },
  { "hint", cmd_hint, "hint : Displays a hint for the next move." },
  { "undo", cmd_undo, "undo [N] : Undoes the last move (or the last N moves)." },
  { "redo", cmd_redo, "redo [N] : Redoes the last undone move (or the last N moves)." },
  { "show", cmd_show,
    "show hand : Displays the current player's hand.\n"
    "show score : Displays the current scores.\n"
    "show history : Displays the move history.\n"
    "show configuration : Displays the configuration." },
  { "set", cmd_set,
    "set PARAM=VALUE : Changes the current configuration, e.g., 'set "
    "debug = true'." },
  { NULL, NULL, NULL } // Sentinel to mark the end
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
    exit(0);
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
  // TODO
  (void)argc;
  (void)game;
  fprintf (stdout, "%s\n", argv[0]);
  return 0;
}

int
cmd_hint (int argc, char **argv, game_t **game)
{
  // TODO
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

sub_command_t sub_cmds[] = { { "hand", show_hand },
                             { "score", show_score },
                             // will add history and configuration later
                             { NULL, NULL } };

void
show_hand (game_t *game)
{
  // For now, displays the current player's hand
  fprintf (
      stdout, "Current player hand: %s\n",
      hand_to_string (*game_get_hand (game, game_get_current_player (game))));
}

void
show_score (game_t *game)
{
  fprintf (stdout, "Current scores are:\n");
  fprintf (stdout, "NORTH: %d\n", game->player_list[NORTH].tricks_won);
  fprintf (stdout, "EAST: %d\n", game->player_list[EAST].tricks_won);
  fprintf (stdout, "SOUTH: %d\n", game->player_list[SOUTH].tricks_won);
  fprintf (stdout, "WEST: %d\n", game->player_list[WEST].tricks_won);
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
          sub_cmds[i].function (*game);
          return 0;
        }
    }

  fprintf (stderr, "Error: '%s' is not a valid show option.\n", argv[1]);
  return 0;

  return 0;
}

int
cmd_set (int argc, char **argv, game_t **game)
{
  // TODO
  (void)argc;
  (void)game;
  fprintf (stdout, "%s\n", argv[0]);
  return 0;
}

int
execute_command (char *line, game_t **game)
{
  if (line == NULL)
    {
      return 0;
    }

  char *argv[MAX_ARGS];
  int argc = 0;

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
          fprintf (stderr, "ERROR : Too many arguments (max is %d)\n",
                   MAX_ARGS);
          return 0;
        }
      token = strtok (NULL, " \n");
    }
  argv[argc] = NULL;

  for (int i = 0; command_table[i].name != NULL; i++)
    {
      if (strcmp (argv[0], command_table[i].name) == 0)
        {
          return command_table[i].function (argc, argv, game);
        }
    }
  fprintf (stderr,
           "ERROR: Unknown command %s. Type 'help' to see all supported "
           "commands\n",
           argv[0]);
  return 0;
}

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