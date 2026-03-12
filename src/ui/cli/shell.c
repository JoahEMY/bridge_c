#define _GNU_SOURCE
#include "core/game.h"
#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include "ui/utils/utils.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
tokenize (char *line, char **argv)
{
  int argc = 0;
  char *token = strtok (line, " \n");
  while (token && argc < MAX_ARGS - 1)
    {
      argv[argc++] = token;
      token = strtok (NULL, " \n");
    }
  argv[argc] = NULL;
  return argc;
}

static int
handle_game_action (game_t *g, char *arg)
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

      if (parse_bid (arg, &lvl, &suit))
        {
          bid_t b = { game_get_current_player (g), BID_CALL, lvl, suit };

          if (!game_add_bid (g, b))
            {
              return fprintf (stderr, "ERROR: invalid bid\n"), 0;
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
      if (parse_card (arg, &card))
        {
          if (game_play_card (g, game_get_current_player (g), card))
            {
              return 1;
            }
          fprintf (stderr, "ERROR: Invalid move\n");
        }
    }
  return -1; // Rien n'a matché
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
  argc = tokenize (line, argv);
  if (argc == 0)
    {
      return 0;
    }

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

  if (handle_game_action (*game, argv[0]) != -1)
    {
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
  int list_index, len;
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
  int list_index, len;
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

  rl_attempted_completion_function = command_completion;
  while (!stop)
    {
      line = readline ("bridge> ");

      if (*line)
        {
          if (line[0] == '+')
            {
              char *search = line + 1; // pour sauter le +
              char *found = search_in_history (search);

              if (found)
                {
                  fprintf (stdout, "found in history : %s\n", found);
                }
              else
                {
                  fprintf (stdout, "no command in history started with %s\n",
                           search);
                }
            }
          else
            {
              add_history (line);
              stop = execute_command (line, &game);
            }
        }

      free (line);
    }

  return 0;
}