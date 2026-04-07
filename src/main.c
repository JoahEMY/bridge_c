#define _POSIX_C_SOURCE 200809L
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/random.h"
#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/utils.h"

void
print_help ()
{
  printf ("Usage: bridge [options]\n");
  printf ("Options:\n");
  printf ("  -h, --help               Show this help message\n");
  printf ("  -V, --version            Show version information\n");
  printf ("  -v, --verbose            Enable verbose mode\n");
  printf ("  -d, --debug              Show debug messages\n");
  printf ("  -s, --seed N             Set the random seed (F6)\n");
  printf ("  -o, --open-game          Start an open game (F8)\n");
  printf ("  -m, --max-games N        Maximum number of games (F9)\n");
  printf (
      "  -a, --ai-player PLAYERS  Set AI players (e.g., NES for North, East, "
      "South; A for all)\n");
  printf ("      --ai-time SEC        Set AI bounded time (F29)\n");
  printf (
      "      --ai-expecti-depth N Set ExpectiMinimax search depth (F32)\n");
  printf ("  -x, --shuffle ALGO       Set shuffle algorithm (F7)\n");
  printf ("  -g, --gui                Launch Graphical User Interface (F5)\n");
  printf ("      --ai-mode MODE       Set AI generic mode (F34, F35, etc.)\n");
  printf ("      --ai-pimc-samples N  Set AI PIMC samples count\n");
  printf ("      --ai-expecti-scoring SCORING Set AI expecti scoring mode\n");
  printf ("      --server PORT        Start a server on given port (F38)\n");
  printf ("      --daemon             Run server in daemon mode (F39)\n");
}

int
main (int argc, char *argv[])
{
  config_info_t config = { 0 };

  // F2: Load config from ~/.bridgerc
  load_bridgerc (&config);

  init_symbols (&config);

  int opt;
  static struct option long_options[]
      = { { "help", no_argument, 0, 'h' },
          { "version", no_argument, 0, 'V' },
          { "verbose", no_argument, 0, 'v' },
          { "debug", no_argument, 0, 'd' },
          { "seed", required_argument, 0, 's' },
          { "open-game", no_argument, 0, 'o' },
          { "max-games", required_argument, 0, 'm' },
          { "ai-player", required_argument, 0, 'a' },
          { "ai-time", required_argument, 0, 't' },
          { "ai-expecti-depth", required_argument, 0, 'e' },
          { "shuffle", required_argument, 0, 'x' },
          { "gui", no_argument, 0, 'g' },
          { "ai-mode", required_argument, 0, 1001 },
          { "ai-pimc-samples", required_argument, 0, 1002 },
          { "ai-expecti-scoring", required_argument, 0, 1003 },
          { "server", required_argument, 0, 1004 },
          { "daemon", no_argument, 0, 1005 },
          { 0, 0, 0, 0 } };

  while ((opt
          = getopt_long (argc, argv, "hVvds:om:a:x:gt:e:", long_options, NULL))
         != -1)
    {
      switch (opt)
        {
        case 'h':
          print_help ();
          return EXIT_SUCCESS;
        case 'V':
          printf ("Bridge Version 1.0\n");
          return EXIT_SUCCESS;
        case 'v':
          printf ("Verbose mode enabled\n");
          config.verbose = true;
          break;
        case 'd':
          printf ("Showing debug messages\n");
          config.settings.debug = true;
          break;
        case 's':
          config.settings.random_seed = (unsigned int)atoi (optarg);
          break;
        case 'o':
          printf ("Showing all cards\n");
          config.open_game = true;
          break;
        case 'm':
          config.max_games = atoi (optarg);
          break;
        case 'a':
          /* Validate each character in the AI player string */
          for (int i = 0; optarg[i] != '\0'; i++)
            {
              char c = optarg[i];
              if (c != 'n' && c != 'N' && c != 's' && c != 'S' && c != 'e'
                  && c != 'E' && c != 'w' && c != 'W' && c != 'a' && c != 'A')
                {
                  fprintf (
                      stderr,
                      "Error: Invalid AI player '%s'. Each character "
                      "must be one of n, e, s, w, a (case insensitive).\n",
                      optarg);
                  exit (EXIT_FAILURE);
                }
            }
          free (config.ai_player);
          config.ai_player = strdup (optarg);
          if (!config.ai_player)
            {
              fprintf (stderr, "Error: Memory allocation failed\n");
              exit (EXIT_FAILURE);
            }
          break;
        case 't':
          config.settings.ai_time = atoi (optarg);
          break;
        case 'e':
          config.settings.ai_expecti_depth = atoi (optarg);
          break;
        case 'x':
          strncpy (config.settings.shuffle_algo, optarg,
                   sizeof (config.settings.shuffle_algo) - 1);
          config.settings
              .shuffle_algo[sizeof (config.settings.shuffle_algo) - 1]
              = '\0';
          break;
        case 'g':
          config.gui = true;
          break;
        case 1001:
          if (strcmp (optarg, "pimc") == 0)
            config.settings.ai_mode = AI_PIMC;
          else if (strcmp (optarg, "random") == 0)
            config.settings.ai_mode = AI_RANDOM;
          else
            config.settings.ai_mode = AI_EXPECTIMINIMAX;
          break;
        case 1002:
          config.settings.ai_pimc_samples = atoi (optarg);
          break;
        case 1003:
          strncpy (config.settings.ai_expecti_scoring, optarg,
                   sizeof (config.settings.ai_expecti_scoring) - 1);
          config.settings
              .ai_expecti_scoring[sizeof (config.settings.ai_expecti_scoring)
                                  - 1]
              = '\0';
          break;
        case 1004:
          config.server_port = atoi (optarg);
          break;
        case 1005:
          config.daemon = true;
          break;
        default:
          print_help ();
          return EXIT_FAILURE;
        }
    }

  // open-game is only active in debug mode
  if (!config.settings.debug)
    {
      config.open_game = false;
    }

  if (config.server_port > 0 || config.daemon)
    {
      printf ("Network/Server is not implemented yet.\n");
      return EXIT_SUCCESS;
    }

  if (config.settings.ai_mode != AI_EXPECTIMINIMAX
      || config.settings.ai_expecti_scoring[0] != '\0'
      || config.settings.ai_pimc_samples > 0)
    {
      printf ("Advanced AI features are not implemented yet.\n");
    }

  random_init (config.settings.random_seed);

  printf ("Welcome to Bridge. Use -h for help.\n");
  int ret;
  if (config.gui)
    {
      ret = launch_gui (&config);
    }
  else
    {
      ret = launch_cli (&config);
    }
  free_config (&config);
  return ret;
}