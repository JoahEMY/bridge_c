#define _GNU_SOURCE
#include "core/game.h"
#include "core/save.h"
#include "network/client.h"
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
          return game_add_bid (g, (bid_t){ game_get_current_player (g),
                                           BID_PASS, 0, UNKNOWN_SUIT });
        }

      if (!strcmp (arg, "X"))
        {
          bid_t b
              = { game_get_current_player (g), BID_DOUBLE, 0, UNKNOWN_SUIT };
          if (!game_add_bid (g, b))
            return fprintf (stderr, "ERROR: invalid double\n"), 0;
          return 1;
        }

      if (!strcmp (arg, "XX"))
        {
          bid_t b
              = { game_get_current_player (g), BID_REDOUBLE, 0, UNKNOWN_SUIT };
          if (!game_add_bid (g, b))
            return fprintf (stderr, "ERROR: invalid redouble\n"), 0;
          return 1;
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
  int action_res;
  if (config->server_addr != NULL)
    {
      /* MODE RÉSEAU : On n'applique pas l'action localement,
         on l'envoie au serveur ! */
      action_res = handle_network_action (line, *game, config);
    }
  else
    {
      /* MODE LOCAL : On garde ton comportement actuel */
      action_res = handle_game_action (*game, argv[0], config);
    }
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

static void
print_turn_context (const game_t *g, bool open_game)
{
  if (g == NULL || g->phase == PHASE_FINISHED)
    return;

  direction_t cur = game_get_current_player (g);
  printf ("\n=== %s's turn [%s] ===\n", direction_to_string (cur),
          g->phase == PHASE_BIDDING ? "Bidding" : "Play");

  if (g->phase == PHASE_BIDDING)
    {
      int count;
      const bid_t *bids = game_get_bids (g, &count);
      if (count > 0)
        {
          int start = (count > 8) ? count - 8 : 0;
          printf ("Bids:");
          for (int i = start; i < count; i++)
            {
              bid_t b = bids[i];
              if (b.type == BID_PASS)
                printf ("  %s:P", direction_to_string (b.bidder));
              else if (b.type == BID_DOUBLE)
                printf ("  %s:X", direction_to_string (b.bidder));
              else if (b.type == BID_REDOUBLE)
                printf ("  %s:XX", direction_to_string (b.bidder));
              else
                printf ("  %s:%d%s", direction_to_string (b.bidder), b.level,
                        color_to_string (b.strain));
            }
          printf ("\n");
        }
    }
  else
    {
      printf ("Contract: %d%s by %s\n", g->contract_level,
              color_to_string (g->trump), direction_to_string (g->declarer));
      int ns = game_get_tricks_won (g, NORTH) + game_get_tricks_won (g, SOUTH);
      int ew = game_get_tricks_won (g, EAST) + game_get_tricks_won (g, WEST);
      printf ("Tricks — NS: %d  EW: %d\n", ns, ew);

      const trick_t *t = game_get_current_trick (g);
      direction_t leader = t->leader;
      int cards_played = 0;
      direction_t d = leader;
      while (d != cur)
        {
          cards_played++;
          d = get_next_player (d);
        }
      if (cards_played > 0)
        {
          printf ("Table:");
          d = leader;
          for (int i = 0; i < cards_played; i++)
            {
              card_t c = t->cards[d];
              printf ("  %s:%s%s", direction_to_string (d),
                      value_to_string (c.value), color_to_string (c.color));
              d = get_next_player (d);
            }
          printf ("\n");
        }
    }

  if (open_game)
    {
      for (int i = 0; i < 4; i++)
        {
          direction_t di = (direction_t)i;
          printf ("%s:\n", direction_to_string (di));
          print_hand (*game_get_hand (g, di));
        }
    }
  else
    {
      printf ("Hand:\n");
      print_hand (*game_get_hand (g, cur));
    }
}

int
launch_cli (config_info_t *config, game_t *game)
{
  if (config && config->verbose)
    fprintf (stdout, "[INFO] Entering CLI mode...\n");

  printf ("--- Bridge CLI Mode ---\n");
  printf ("Type 'help' for commands or 'exit' to quit.\n");

  char *line;
  int stop = 0;
  int games_played = 0;
  bool was_finished = false;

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

  apply_config_to_game (game, config);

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

      if (game != NULL && !game_is_finished (game))
        print_turn_context (game, config->open_game && config->debug);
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
  if (config && config->verbose)
    fprintf (stdout, "[INFO] CLI session ended. Goodbye!\n");

  return 0;
}