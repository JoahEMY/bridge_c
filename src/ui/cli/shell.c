#define _GNU_SOURCE
#include "core/game.h"
#include "core/save.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
handle_game_action (game_t *g, char *arg, config_info_t *config)
{
  if (g->phase == PHASE_BIDDING)
    {
      int lvl;
      color_t suit;
      if (!strcmp (arg, "P") || !strcmp (arg, "PASS"))
        {
          return game_add_bid (
              g, (bid_t){ game_get_current_player (g), BID_PASS, 0, 0 });
        }

      if (parse_bid (arg, &lvl, &suit, config))
        {
          bid_t b = { game_get_current_player (g), BID_CALL, lvl, suit };

          if (!game_add_bid (g, b))
            {
              return fprintf (stderr, "ERROR: invalid bid command\n"), 0;
            }

          if (lvl > g->contract_level
              || (lvl == g->contract_level && suit > g->trump))
            {
              g->contract_level = lvl;
              g->trump = suit;
            }
          return 1;
        }
    }
  else if (g->phase == PHASE_PLAY)
    {
      card_t card;
      if (parse_card (arg, &card, config))
        {
          if (game_play_card (g, game_get_current_player (g), card))
            {
              return 1;
            }
          fprintf (stderr, "ERROR: Invalid move\n");
        }
    }
  return -1; // No match found
}

int
execute_command (char *line, game_t **game, config_info_t *config)
{
  /* Early exit if the input line is empty or NULL */
  if (line == NULL)
    {
      return 0;
    }

  if (config && config->debug)
    fprintf (stdout, "[DEBUG] Shell received line: '%s'\n", line);

  char *argv[MAX_ARGS];
  int argc = 0;

  /* Tokenize the input string using spaces and newlines as delimiters */
  char *separator = " \n\r\t";
  argc = tokenize (line, argv, separator, config);
  if (argc == 0)
    {
      return 0;
    }

  /* 1. Check if the first argument matches a known command in the command
   * table
   */
  for (int i = 0; command_table[i].name != NULL; i++)
    {
      if (strcmp (argv[0], command_table[i].name) == 0)
        {
          if (config && config->debug)
            fprintf (stdout, "[DEBUG] Dispatching to command: %s\n", argv[0]);

          /* Execute the command's associated function */
          return command_table[i].function (argc, argv, game, config);
        }
    }

  int action_res = handle_game_action (*game, argv[0], config);
  if (action_res != -1)
    {
      if (config && config->verbose && action_res == 1)
        fprintf (stdout, "[INFO] Action '%s' executed successfully.\n",
                 argv[0]);

      return 0;
    }

  /* 3. If neither a command nor a valid card format was found */
  fprintf (stderr,
           "ERROR: Unknown command '%s'. Type 'help' to see all supported "
           "commands.\n",
           argv[0]);

  return 0;
}

char *
search_in_history (const char *search)
{
  if (!search)
    {
      return NULL;
    }

  HIST_ENTRY **hist_list = history_list ();
  if (hist_list)
    {
      for (int i = history_length - 1; i >= 0; i--)
        {
          if (strncmp (hist_list[i]->line, search, strlen (search)) == 0)
            {
              return hist_list[i]->line;
            }
        }
    }
  return NULL;
}

char *
command_generator (const char *text, int state)
{
  static int list_index, len;
  const char *name;

  if (!state)
    {
      list_index = 0;
      len = strlen (text);
    }

  while ((name = command_table[list_index].name))
    {
      list_index++;
      if (strncmp (name, text, len) == 0)
        {
          return strdup (name);
        }
    }
  return NULL;
}

char *
sub_command_generator (const char *text, int state)
{
  static int list_index, len;
  const char *name;

  if (!state)
    {
      list_index = 0;
      len = strlen (text);
    }

  while ((name = sub_cmds[list_index].name))
    {
      list_index++;
      if (strncmp (name, text, len) == 0)
        {
          return strdup (name);
        }
    }
  return NULL;
}

char **
command_completion (const char *text, int start, int end)
{
  (void)end;
  rl_attempted_completion_over = 1;

  if (start == 0)
    {
      return rl_completion_matches (text, command_generator);
    }

  if (start > 0 && strncmp (rl_line_buffer, "show", 4) == 0)
    {
      return rl_completion_matches (text, sub_command_generator);
    }
  return NULL;
}

int
launch_cli (config_info_t *config)
{
  if (config && config->verbose)
    fprintf (stdout, "[INFO] Entering CLI mode...\n");

  printf ("--- Bridge CLI Mode ---\n");
  printf ("Type 'help' for commands or 'exit' to quit.\n");

  char *line;
  int stop = 0;
  int games_played = 0;
  bool was_finished = false;

  game_t *game;

  if (!config->game_name)
    {
      game = game_new ();
    }
  else
    {
      game = game_new ();
      if (game != NULL && !load_from_file (game, config->game_name))
        {
          fprintf (stderr, "ERROR: Failed to load '%s'. Starting new game.\n",
                   config->game_name);
          game_init (game);
        }
    }

  if (game != NULL && config != NULL)
    {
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
          strncpy (game->settings.ai_expecti_scoring,
                   config->ai_expecti_scoring,
                   sizeof (game->settings.ai_expecti_scoring) - 1);
          game->settings
              .ai_expecti_scoring[sizeof (game->settings.ai_expecti_scoring)
                                  - 1]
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
          char p = config->ai_player[0];
          game->player_list[NORTH].is_ai
              = (p == 'a' || p == 'A' || p == 'n' || p == 'N');
          game->player_list[SOUTH].is_ai
              = (p == 'a' || p == 'A' || p == 's' || p == 'S');
          game->player_list[EAST].is_ai
              = (p == 'a' || p == 'A' || p == 'e' || p == 'E');
          game->player_list[WEST].is_ai
              = (p == 'a' || p == 'A' || p == 'w' || p == 'W');
        }
    }

  rl_attempted_completion_function = command_completion;
  while (!stop)
    {
      if (game != NULL && game_is_finished (game))
        {
          if (!was_finished)
            {
              was_finished = true;
              games_played++;
              if (config->max_games > 0 && games_played >= config->max_games)
                {
                  printf ("\n[INFO] Reached maximum number of games (%d). "
                          "Exiting...\n",
                          config->max_games);
                  break;
                }
              printf ("\n[INFO] Game is finished!\n");
              score_result_t s = game_calculate_score (game);
              int ns = game_get_tricks_won (game, NORTH)
                       + game_get_tricks_won (game, SOUTH);
              int ew = game_get_tricks_won (game, EAST)
                       + game_get_tricks_won (game, WEST);
              const char *declarer_side
                  = (game->declarer == NORTH || game->declarer == SOUTH)
                        ? "NS"
                        : "EW";
              printf ("Contract: %d%s by %s — Tricks NS: %d  EW: %d\n",
                      game->contract_level, color_to_string (game->trump),
                      direction_to_string (game->declarer), ns, ew);
              printf ("Score %s: %d\n", declarer_side, s.declarer_total);
              printf ("Type 'new' to start another.\n");
            }
        }
      else
        {
          was_finished = false;
        }

      line = readline (">> ");

      if (!line)
        {
          /* EOF reached (Ctrl+D) */
          break;
        }

      if (*line)
        {
          if (line[0] == '+')
            {
              char *search = line + 1; // skip the +
              char *found = search_in_history (search);

              if (found)
                {
                  fprintf (stdout, "found in history: %s\n", found);
                }
              else
                {
                  fprintf (stdout, "no command in history starting with %s\n",
                           search);
                }
            }
          else
            {
              add_history (line);
              stop = execute_command (line, &game, config);
            }
        }

      free (line);
    }

  if (game != NULL)
    {
      game_free (game);
    }

  if (config && config->verbose)
    fprintf (stdout, "[INFO] CLI session ended. Goodbye!\n");

  return 0;
}