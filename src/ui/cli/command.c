#include "ui/cli/command.h"
#include "core/game.h"
#include "core/history.h"
#include "core/save.h"
#include "ui/cli/cli.h"
#include "ui/utils/utils.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

command_t command_table[] = {
  { "new", cmd_new,
    "new [ARGS]: Starts a new game. If arguments are added, it is "
    "possible to play against an AI, choose your color, etc." },
  { "help", cmd_help,
    "help [CMD]: Displays help for the shell or for 'CMD'." },
  { "quit", cmd_quit, "quit: Quits the program." },
  { "load", cmd_load, "load FILE: Loads a game from a file." },
  { "save", cmd_save, "save FILE: Saves the current game." },
  { "shuffle", cmd_shuffle, "shuffle: Shuffles the deck." },
  { "hint", cmd_hint, "hint: Displays a tip for the move to play." },
  { "undo", cmd_undo, "undo [N]: Undoes the last move (or the last N)." },
  { "redo", cmd_redo,
    "redo [N]: Redoes the last undone move (or the last N)." },
  { "show", cmd_show,
    "show hand: Displays the player's current hand.\n"
    "show score: Displays the players' current score.\n"
    "show history: Displays the history of moves played.\n"
    "show configuration: Displays the configuration." },
  { "set", cmd_set,
    "set PARAM=VALUE: Changes the current configuration, for example: 'set "
    "debug = true'." },
  { NULL, NULL, NULL } // End marker
};

int
cmd_new (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_new\n");

  if (*game != NULL)
    {
      if (config && config->verbose)
        fprintf (stdout, "[INFO] Freeing previous game session.\n");
      game_free (*game);
    }

  *game = game_new ();

  if (*game != NULL && config != NULL)
    {
      (*game)->settings.random_seed = config->seed;
      (*game)->settings.debug = config->debug;
      if (config->ai_time > 0)
        (*game)->settings.ai_time = config->ai_time;
      if (config->ai_mode != NULL)
        {
          if (strcmp (config->ai_mode, "pimc") == 0)
            (*game)->settings.ai_mode = AI_PIMC;
          else if (strcmp (config->ai_mode, "random") == 0)
            (*game)->settings.ai_mode = AI_RANDOM;
          else
            (*game)->settings.ai_mode = AI_EXPECTIMINIMAX;
        }
      if (config->shuffle_algo != NULL)
        {
          strncpy ((*game)->settings.shuffle_algo, config->shuffle_algo,
                   sizeof ((*game)->settings.shuffle_algo) - 1);
          (*game)
              ->settings
              .shuffle_algo[sizeof ((*game)->settings.shuffle_algo) - 1]
              = '\0';
        }
    }

  if (config && config->verbose)
    fprintf (stdout, "[INFO] New bridge game initialized.\n");

  return 0;
}

int
cmd_help (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;
  (void)game;
  (void)config;

  for (int i = 0; command_table[i].description != NULL; i++)
    {
      fprintf (stdout, "%s\n", command_table[i].description);
    }

  return 0;
}

int
cmd_quit (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_quit\n");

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
              if (save_to_file (*game, filepath))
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
        }
    }

  if (*game != NULL)
    {
      if (config && config->verbose)
        fprintf (stdout, "[INFO] Cleaning up game memory before exit.\n");
      game_free (*game);
      *game = NULL;
    }

  return -1;
}

int
cmd_load (int argc, char **argv, game_t **game, config_info_t *config)
{
  if (argc != 2)
    {
      fprintf (stderr, "ERROR : %d argument given (2 expected)\n", argc);
      return 0;
    }

  if (config && config->debug)
    {
      fprintf (stdout, "[DEBUG] Executing cmd_load\n");
      fprintf (stdout, "[DEBUG] Attempting to load %s\n", argv[1]);
    }

  game_t *temp_game = game_new ();
  if (temp_game == NULL)
    {
      fprintf (stderr, "ERROR: Memory allocation failed\n");
      return 0;
    }

  if (load_from_file (temp_game, argv[1]))
    {
      /* SUCCESS : Pointer Swap */
      if (*game != NULL)
        game_free (*game);
      *game = temp_game;
      fprintf (stdout, "Game loaded successfully!\n");
    }
  else
    {
      /* FAILURE : Cleanup temporary game, keep current game */
      game_free (temp_game);
      fprintf (stderr, "ERROR: Failed to load game from '%s'\n", argv[1]);
    }

  return 0;
}

int
cmd_save (int argc, char **argv, game_t **game, config_info_t *config)
{
  if (argc != 2)
    {
      fprintf (stderr, "ERROR : %d argument given (2 expected)\n", argc);
      return 0;
    }

  if (config && config->debug)
    {
      fprintf (stdout, "[DEBUG] Executing cmd_save\n");
      fprintf (stdout, "[DEBUG] Attempting to save to: %s\n", argv[1]);
    }

  int res = save_to_file (*game, argv[1]);

  if (res && config && config->verbose)
    fprintf (stdout, "[INFO] Game successfully saved to '%s'.\n", argv[1]);

  return 0;
}

int
cmd_shuffle (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_shuffle\n");

  game_deal (*game);
  return 0;
}

int
cmd_hint (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;
  (void)game;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_hint\n");

  return 0;
}

int
cmd_undo (int argc, char **argv, game_t **game, config_info_t *config)
{
  int undo_num = (argc == 1) ? 1 : atoi (argv[1]);

  if (*game == NULL)
    {
      fprintf (stderr, "ERROR: no game in progress\n");
      return 0;
    }

  /* F13: only human players may undo */
  direction_t cur = game_get_current_player (*game);
  if ((*game)->player_list[cur].is_ai)
    {
      fprintf (stderr, "ERROR: only human players can undo\n");
      return 0;
    }

  if (undo_num <= 0)
    {
      fprintf (stderr, "ERROR: invalid number of undo\n");
      return 0;
    }

  if (config && config->debug)
    {
      fprintf (stdout, "[DEBUG] Executing cmd_undo\n");
      fprintf (stdout, "[DEBUG] Undoing %d move(s)\n", undo_num);
    }
  for (int i = 0; i < undo_num; i++)
    {
      if (!game_undo (game))
        {
          fprintf (stderr, "ERROR: cannot undo further\n");
          break;
        }
    }

  if (config && config->verbose)
    fprintf (stdout, "[INFO] Successfully rewound %d move(s).\n", undo_num);
  return 0;
}

int
cmd_redo (int argc, char **argv, game_t **game, config_info_t *config)
{
  int redo_num = (argc == 1) ? 1 : atoi (argv[1]);

  if (*game == NULL)
    {
      fprintf (stderr, "ERROR: no game in progress\n");
      return 0;
    }

  /* F13: only human players may redo */
  direction_t cur = game_get_current_player (*game);
  if ((*game)->player_list[cur].is_ai)
    {
      fprintf (stderr, "ERROR: only human players can redo\n");
      return 0;
    }

  if (redo_num <= 0)
    {
      fprintf (stderr, "ERROR: invalid number of redo\n");
      return 0;
    }

  if (config && config->debug)
    {
      fprintf (stdout, "[DEBUG] Executing cmd_redo\n");
      fprintf (stdout, "[DEBUG] Redoing %d move(s)\n", redo_num);
    }
  for (int i = 0; i < redo_num; i++)
    {
      if (!game_redo (game))
        {
          fprintf (stderr, "ERROR: cannot redo further\n");
          break;
        }
    }

  if (config && config->verbose)
    fprintf (stdout, "[INFO] Successfully restored %d move(s).\n", redo_num);
  return 0;
}

command_t sub_cmds[] = { { "hand", show_hand, NULL },
                         { "score", show_score, NULL },
                         { "history", show_history, NULL },
                         { "config", show_config, NULL },
                         { NULL, NULL, NULL } };

int
show_hand (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing show_hand\n");

  if (config && config->open_game && config->debug)
    {
      fprintf (stdout, "--- OPEN GAME: Showing all hands ---\n");
      for (int i = 0; i < 4; i++)
        {
          direction_t d = (direction_t)i;
          fprintf (stdout, "%s's hand:\n", direction_to_string (d));
          print_hand (*game_get_hand (*game, d));
          fprintf (stdout, "\n");
        }
      if ((*game)->phase != PHASE_BIDDING)
        printf ("trump is %s\n", color_to_string ((*game)->trump));
    }
  else
    {
      fprintf (stdout, "current player hand (%s):\n",
               direction_to_string (game_get_current_player (*game)));
      print_hand (*game_get_hand (*game, game_get_current_player (*game)));
      if ((*game)->phase != PHASE_BIDDING)
        printf ("trump is %s\n", color_to_string ((*game)->trump));
    }
  return 0;
}

int
show_score (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing show_score\n");

  int ns = game_get_tricks_won (*game, NORTH)
           + game_get_tricks_won (*game, SOUTH);
  int ew
      = game_get_tricks_won (*game, EAST) + game_get_tricks_won (*game, WEST);
  fprintf (stdout, "Tricks — NS: %d  EW: %d\n", ns, ew);

  if ((*game)->phase == PHASE_FINISHED)
    {
      score_result_t s = game_calculate_score (*game);
      const char *declarer_side
          = ((*game)->declarer == NORTH || (*game)->declarer == SOUTH) ? "NS"
                                                                       : "EW";
      fprintf (stdout, "Contract: %d%s by %s\n", (*game)->contract_level,
               color_to_string ((*game)->trump),
               direction_to_string ((*game)->declarer));
      fprintf (stdout, "Tricks made: %d / needed: %d\n", s.tricks_made,
               s.tricks_needed);
      if (s.overtricks >= 0)
        fprintf (stdout, "Overtricks: +%d\n", s.overtricks);
      else
        fprintf (stdout, "Undertricks: %d\n", s.overtricks);
      fprintf (stdout, "Score %s: %d\n", declarer_side, s.declarer_total);
    }
  return 0;
}

int
show_history (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing show_history\n");

  if (*game == NULL)
    {
      fprintf (stderr, "ERROR: no game in progress\n");
      return 0;
    }

  // Affiche l'historique directement dans stdout. Deal number = 0 by default
  // for CLI
  history_write (stdout, *game, 0);

  return 0;
}

/* To be implemented */
int
show_config (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;
  (void)game;
  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing show_config\n");

  fprintf (stdout, "Config :\n");
  fprintf (stdout, "Verbose = %d\n", config->verbose);
  fprintf (stdout, "Debug = %d\n", config->debug);
  fprintf (stdout, "Game name = %s\n", config->game_name);
  return 0;
}

int
cmd_show (int argc, char **argv, game_t **game, config_info_t *config)
{
  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_show\n");

  if (argc != 2)
    {
      fprintf (stderr, "Usage: show [hand|score|history|configuration]\n");
      return 0;
    }

  for (int i = 0; sub_cmds[i].name != NULL; i++)
    {
      if (strcmp (argv[1], sub_cmds[i].name) == 0)
        {
          sub_cmds[i].function (argc, argv, game, config);
          return 0;
        }
    }

  fprintf (stderr, "Error: '%s' is not a valid show option.\n", argv[1]);
  return 0;
}

/* To be implemented */
int
cmd_set (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)game;
  if (argc != 2)
    {
      fprintf (stderr, "Usage : set PARAM=VALUE\n");
      return 0;
    }

  char *set_config[2];
  int count = tokenize (argv[1], set_config, "=", config);

  if (count == 2)
    {
      int val = atoi (set_config[1]);
      if (strcmp (set_config[0], "debug") == 0)
        {
          config->debug = val;
          if (config->verbose)
            fprintf (stdout, "[INFO] Debug mode set to %d\n", val);
          return 0;
        }
      else if (strcmp (set_config[0], "verbose") == 0)
        {
          config->verbose = val;
          if (config->verbose)
            fprintf (stdout, "[INFO] Verbose mode set to %d\n", val);
          return 0;
        }
    }

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Set command failed for input: %s\n", argv[1]);

  fprintf (stderr, "ERROR : Invalid parameters\n");
  return 0;
}
