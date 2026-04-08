#include "ui/cli/command.h"
#include "ai/ai.h"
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

void
apply_config_to_game (game_t *game, const config_info_t *config)
{
  if (game == NULL || config == NULL)
    return;

  game->settings.random_seed = config->seed;
  game->settings.debug = config->debug;
  if (config->ai_time > 0)
    game->settings.ai_time = config->ai_time;
  if (config->turns_limit > 0)
    game->settings.turns_limit = config->turns_limit;
  if (config->blitz)
    game->settings.blitz = true;
  if (config->ai_mode != NULL)
    {
      if (strcmp (config->ai_mode, "pimc") == 0)
        game->settings.ai_mode = AI_PIMC;
      else if (strcmp (config->ai_mode, "random") == 0)
        game->settings.ai_mode = AI_RANDOM;
      else
        game->settings.ai_mode = AI_EXPECTIMINIMAX;
    }
  if (config->ai_expecti_depth > 0)
    game->settings.ai_expecti_depth = config->ai_expecti_depth;
  if (config->ai_pimc_samples > 0)
    game->settings.ai_pimc_samples = config->ai_pimc_samples;
  if (config->ai_expecti_scoring != NULL)
    {
      strncpy (game->settings.ai_expecti_scoring, config->ai_expecti_scoring,
               sizeof (game->settings.ai_expecti_scoring) - 1);
      game->settings
          .ai_expecti_scoring[sizeof (game->settings.ai_expecti_scoring) - 1]
          = '\0';
    }
  if (config->shuffle_algo != NULL)
    {
      strncpy (game->settings.shuffle_algo, config->shuffle_algo,
               sizeof (game->settings.shuffle_algo) - 1);
      game->settings.shuffle_algo[sizeof (game->settings.shuffle_algo) - 1]
          = '\0';
    }
  if (config->ai_player != NULL)
    {
      /* Reset all players to human first */
      game->player_list[NORTH].is_ai = false;
      game->player_list[SOUTH].is_ai = false;
      game->player_list[EAST].is_ai = false;
      game->player_list[WEST].is_ai = false;

      /* Parse each character to set AI players */
      for (int i = 0; config->ai_player[i] != '\0'; i++)
        {
          char p = config->ai_player[i];
          if (p == 'a' || p == 'A')
            {
              game->player_list[NORTH].is_ai = true;
              game->player_list[SOUTH].is_ai = true;
              game->player_list[EAST].is_ai = true;
              game->player_list[WEST].is_ai = true;
              break;
            }
          if (p == 'n' || p == 'N')
            game->player_list[NORTH].is_ai = true;
          if (p == 's' || p == 'S')
            game->player_list[SOUTH].is_ai = true;
          if (p == 'e' || p == 'E')
            game->player_list[EAST].is_ai = true;
          if (p == 'w' || p == 'W')
            game->player_list[WEST].is_ai = true;
        }
    }
}

int
cmd_new (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_new\n");

  /* Carry scores within a session; reset when a session just ended */
  int prev_ns = 0, prev_ew = 0;
  bool session_ended = (config && config->max_games > 0
                        && config->games_played >= config->max_games);
  if (*game != NULL)
    {
      if (!session_ended)
        {
          prev_ns = (*game)->ns_score;
          prev_ew = (*game)->ew_score;
        }
      if (config && config->verbose)
        fprintf (stdout, "[INFO] Freeing previous game session.\n");
      game_free (*game);
    }

  if (session_ended)
    config->games_played = 0;

  *game = game_new ();
  (*game)->ns_score = prev_ns;
  (*game)->ew_score = prev_ew;
  apply_config_to_game (*game, config);
  game_deal (*game);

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

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing cmd_hint\n");

  if (game == NULL || *game == NULL)
    {
      fprintf (stdout, "No game in progress.\n");
      return 1;
    }

  game_t *g = *game;

  if (g->phase == PHASE_FINISHED)
    {
      fprintf (stdout, "The game is already finished.\n");
      return 1;
    }

  direction_t player = g->current_player;

  /* Temporarily mark current player as AI so the AI functions accept the call
   */
  bool saved_is_ai = g->player_list[player].is_ai;
  g->player_list[player].is_ai = true;

  if (g->phase == PHASE_BIDDING)
    {
      bid_t hint = ai_select_bid (g);

      g->player_list[player].is_ai = saved_is_ai;

      if (hint.type == BID_PASS)
        fprintf (stdout, "[Hint] %s: PASS\n", direction_to_string (player));
      else if (hint.type == BID_DOUBLE)
        fprintf (stdout, "[Hint] %s: DOUBLE\n", direction_to_string (player));
      else if (hint.type == BID_REDOUBLE)
        fprintf (stdout, "[Hint] %s: REDOUBLE\n",
                 direction_to_string (player));
      else
        fprintf (stdout, "[Hint] %s: %d%s\n", direction_to_string (player),
                 hint.level, color_to_string (hint.strain));
    }
  else /* PHASE_PLAY */
    {
      card_t hint = ai_select_card (g);

      g->player_list[player].is_ai = saved_is_ai;

      if (hint.id == -1)
        fprintf (stdout, "[Hint] No valid card found.\n");
      else
        {
          fprintf (stdout, "[Hint] %s: ", direction_to_string (player));
          print_card (hint);
          fprintf (stdout, "\n");
        }
    }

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

  // Print history to stdout. Deal number = 0 by default for CLI.
  history_write (stdout, *game, 0);

  return 0;
}

int
show_config (int argc, char **argv, game_t **game, config_info_t *config)
{
  (void)argc;
  (void)argv;
  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Executing show_config\n");

  fprintf (stdout, "=== Session ===\n");
  fprintf (stdout, "verbose       = %s\n", config->verbose ? "true" : "false");
  fprintf (stdout, "debug         = %s\n", config->debug ? "true" : "false");
  fprintf (stdout, "open-game     = %s\n",
           config->open_game ? "true" : "false");
  fprintf (stdout, "game-name     = %s\n",
           config->game_name ? config->game_name : "(none)");
  fprintf (stdout, "max-games     = %d\n", config->max_games);

  if (*game == NULL)
    {
      fprintf (stdout, "(no active game)\n");
      return 0;
    }

  const settings_t *s = &(*game)->settings;
  const char *mode_str = "expectiminimax";
  if (s->ai_mode == AI_RANDOM)
    mode_str = "random";
  else if (s->ai_mode == AI_PIMC)
    mode_str = "pimc";

  fprintf (stdout, "\n=== Game settings ===\n");
  fprintf (stdout, "seed              = %u\n", s->random_seed);
  fprintf (stdout, "shuffle           = %s\n",
           s->shuffle_algo[0] ? s->shuffle_algo : "fisher-yates");
  fprintf (stdout, "blitz             = %s\n", s->blitz ? "true" : "false");
  fprintf (stdout, "turns-limit       = %d\n", s->turns_limit);
  fprintf (stdout, "ai-time           = %d\n", s->ai_time);
  fprintf (stdout, "ai-mode           = %s\n", mode_str);
  fprintf (stdout, "ai-expecti-depth  = %d\n", s->ai_expecti_depth);
  fprintf (stdout, "ai-pimc-samples   = %d\n", s->ai_pimc_samples);
  fprintf (stdout, "ai-expecti-scoring= %s\n",
           s->ai_expecti_scoring[0] ? s->ai_expecti_scoring : "(default)");

  fprintf (stdout, "\n=== AI players ===\n");
  const char *dirs[4] = { "North", "East", "South", "West" };
  for (int i = 0; i < 4; i++)
    fprintf (stdout, "%-5s = %s\n", dirs[i],
             (*game)->player_list[i].is_ai ? "AI" : "human");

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

int
cmd_set (int argc, char **argv, game_t **game, config_info_t *config)
{
  if (argc != 2)
    {
      fprintf (stderr, "Usage: set PARAM=VALUE\n");
      return 0;
    }

  char *tokens[2];
  if (tokenize (argv[1], tokens, "=", config) != 2)
    {
      fprintf (stderr, "ERROR: set requires PARAM=VALUE format\n");
      return 0;
    }

  char *key = tokens[0];
  char *val = tokens[1];
  bool bool_val = (strcmp (val, "true") == 0 || strcmp (val, "1") == 0);
  int int_val = atoi (val);
  game_t *g = (game && *game) ? *game : NULL;

  if (strcmp (key, "debug") == 0)
    {
      config->debug = bool_val;
      if (g)
        g->settings.debug = bool_val;
    }
  else if (strcmp (key, "verbose") == 0)
    {
      config->verbose = bool_val;
    }
  else if (strcmp (key, "blitz") == 0)
    {
      config->blitz = bool_val;
      if (g)
        g->settings.blitz = bool_val;
    }
  else if (strcmp (key, "seed") == 0)
    {
      config->seed = (unsigned int)int_val;
      if (g)
        g->settings.random_seed = (unsigned int)int_val;
    }
  else if (strcmp (key, "turns-limit") == 0)
    {
      config->turns_limit = int_val;
      if (g)
        g->settings.turns_limit = int_val;
    }
  else if (strcmp (key, "ai-time") == 0)
    {
      config->ai_time = int_val;
      if (g)
        g->settings.ai_time = int_val;
    }
  else if (strcmp (key, "shuffle") == 0)
    {
      config->shuffle_algo = val;
      if (g)
        {
          strncpy (g->settings.shuffle_algo, val,
                   sizeof (g->settings.shuffle_algo) - 1);
          g->settings.shuffle_algo[sizeof (g->settings.shuffle_algo) - 1]
              = '\0';
        }
    }
  else if (strcmp (key, "ai-mode") == 0)
    {
      config->ai_mode = val;
      if (g)
        {
          if (strcmp (val, "pimc") == 0)
            g->settings.ai_mode = AI_PIMC;
          else if (strcmp (val, "random") == 0)
            g->settings.ai_mode = AI_RANDOM;
          else
            g->settings.ai_mode = AI_EXPECTIMINIMAX;
        }
    }
  else if (strcmp (key, "ai-player") == 0)
    {
      config->ai_player = val;
      if (g)
        {
          /* Reset all players to human first */
          g->player_list[NORTH].is_ai = false;
          g->player_list[SOUTH].is_ai = false;
          g->player_list[EAST].is_ai = false;
          g->player_list[WEST].is_ai = false;

          /* Parse each character to set AI players */
          for (int i = 0; val[i] != '\0'; i++)
            {
              char p = val[i];
              if (p == 'a' || p == 'A')
                {
                  g->player_list[NORTH].is_ai = true;
                  g->player_list[SOUTH].is_ai = true;
                  g->player_list[EAST].is_ai = true;
                  g->player_list[WEST].is_ai = true;
                  break;
                }
              if (p == 'n' || p == 'N')
                g->player_list[NORTH].is_ai = true;
              if (p == 's' || p == 'S')
                g->player_list[SOUTH].is_ai = true;
              if (p == 'e' || p == 'E')
                g->player_list[EAST].is_ai = true;
              if (p == 'w' || p == 'W')
                g->player_list[WEST].is_ai = true;
            }
        }
    }
  else if (strcmp (key, "ai-expecti-depth") == 0)
    {
      config->ai_expecti_depth = int_val;
      if (g)
        g->settings.ai_expecti_depth = int_val;
    }
  else if (strcmp (key, "ai-pimc-samples") == 0)
    {
      config->ai_pimc_samples = int_val;
      if (g)
        g->settings.ai_pimc_samples = int_val;
    }
  else if (strcmp (key, "ai-expecti-scoring") == 0)
    {
      config->ai_expecti_scoring = val;
      if (g)
        {
          strncpy (g->settings.ai_expecti_scoring, val,
                   sizeof (g->settings.ai_expecti_scoring) - 1);
          g->settings
              .ai_expecti_scoring[sizeof (g->settings.ai_expecti_scoring) - 1]
              = '\0';
        }
    }
  else
    {
      if (config->debug)
        fprintf (stdout, "[DEBUG] Set command failed for input: %s\n",
                 argv[1]);
      fprintf (stderr, "ERROR: Unknown parameter '%s'\n", key);
      return 0;
    }

  if (config->verbose)
    fprintf (stdout, "[INFO] %s = %s\n", key, val);
  return 0;
}
