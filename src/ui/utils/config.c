#define _POSIX_C_SOURCE 200809L
#include "ui/cli/command.h"
#include "ui/utils/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void
load_bridgerc (config_info_t *config)
{
  char *home = getenv ("HOME");
  if (!home)
    return;

  char filepath[512];
  snprintf (filepath, sizeof (filepath), "%s/.bridgerc", home);

  FILE *file = fopen (filepath, "r");
  if (!file)
    {
      // Missing file: create a minimal default configuration file
      file = fopen (filepath, "w");
      if (file)
        {
          fprintf (file, "[defaults]\n");
          fprintf (file, "verbose = false\n");
          fprintf (file, "debug = false\n");
          fprintf (file, "open_game = false\n");
          fclose (file);
        }
      return;
    }

  char line[256];
  int line_num = 0;

  while (fgets (line, sizeof (line), file))
    {
      line_num++;

      // Keep a copy of the line for potential error messages
      char original_line[256];
      strcpy (original_line, line);

      // Skip comments and INI section headers
      if (line[0] == '#' || line[0] == ';' || line[0] == '[')
        {
          continue;
        }

      char *argv[MAX_ARGS];
      // Tokenize the line
      int count = tokenize (line, argv, "=\n\r\t ", config);

      // Empty line
      if (count == 0)
        continue;

      // If less than 2 arguments (no key=value format), the format is invalid
      if (count < 2)
        {
          fprintf (stderr,
                   "Warning: Invalid configuration file at line %d : %s\n",
                   line_num, original_line);
          continue; // Continue normally without crashing
        }

      char *key = argv[0];
      char *value = argv[1];

      if (strcmp (key, "verbose") == 0)
        {
          config->verbose
              = (strcmp (value, "true") == 0 || strcmp (value, "1") == 0);
        }
      else if (strcmp (key, "debug") == 0)
        {
          config->settings.debug
              = (strcmp (value, "true") == 0 || strcmp (value, "1") == 0);
        }
      else if (strcmp (key, "open_game") == 0 || strcmp (key, "open") == 0)
        {
          config->open_game
              = (strcmp (value, "true") == 0 || strcmp (value, "1") == 0);
        }
      else if (strcmp (key, "max_games") == 0)
        {
          config->max_games = atoi (value);
        }
      else if (strcmp (key, "seed") == 0)
        {
          config->settings.random_seed = (unsigned int)atoi (value);
        }
      else if (strcmp (key, "ai_player") == 0)
        {
          if (config->ai_player)
            free (config->ai_player);
          config->ai_player = malloc (strlen (value) + 1);
          if (config->ai_player)
            strcpy (config->ai_player, value);
        }
      else if (strcmp (key, "ai_time") == 0 || strcmp (key, "timeout") == 0)
        {
          config->settings.ai_time = atoi (value);
        }
      else if (strcmp (key, "ai_expecti_depth") == 0)
        {
          config->settings.ai_expecti_depth = atoi (value);
        }
      else if (strcmp (key, "shuffle_algo") == 0)
        {
          strncpy (config->settings.shuffle_algo, value,
                   sizeof (config->settings.shuffle_algo) - 1);
          config->settings
              .shuffle_algo[sizeof (config->settings.shuffle_algo) - 1]
              = '\0';
        }
      else if (strcmp (key, "ai_mode") == 0)
        {
          if (strcmp (value, "pimc") == 0)
            config->settings.ai_mode = AI_PIMC;
          else if (strcmp (value, "random") == 0)
            config->settings.ai_mode = AI_RANDOM;
          else
            config->settings.ai_mode = AI_EXPECTIMINIMAX;
        }
      else if (strcmp (key, "ai_pimc_samples") == 0)
        {
          config->settings.ai_pimc_samples = atoi (value);
        }
      else if (strcmp (key, "ai_expecti_scoring") == 0)
        {
          strncpy (config->settings.ai_expecti_scoring, value,
                   sizeof (config->settings.ai_expecti_scoring) - 1);
          config->settings
              .ai_expecti_scoring[sizeof (config->settings.ai_expecti_scoring)
                                  - 1]
              = '\0';
        }
      else if (strcmp (key, "server_port") == 0)
        {
          config->server_port = atoi (value);
        }
      else if (strcmp (key, "daemon") == 0)
        {
          config->daemon
              = (strcmp (value, "true") == 0 || strcmp (value, "1") == 0);
        }
      else if (strcmp (key, "gui") == 0)
        {
          config->gui
              = (strcmp (value, "true") == 0 || strcmp (value, "1") == 0);
        }
    }

  fclose (file);
}

void
free_config (config_info_t *config)
{
  free (config->ai_player);
  free (config->game_name);
  free (config->server_addr);
  config->ai_player = NULL;
  config->game_name = NULL;
  config->server_addr = NULL;
}
