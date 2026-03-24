#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "core/random.h"
#include "ui/cli/cli.h"
#include "ui/utils/utils.h"

void
print_help ()
{
  printf ("Usage: bridge [options]\n");
  printf ("Options:\n");
<<<<<<< HEAD
  printf ("  -h, --help               Show this help message\n");
  printf ("  -V, --version            Show version information\n");
  printf ("  -v, --verbose            Enable verbose mode\n");
  printf ("  -d, --debug              Show debug messages\n");
  printf ("  -s, --seed N             Set the random seed (F6)\n");
  printf ("  -o, --open-game          Start an open game (F8)\n");
  printf ("  -m, --max-games N        Maximum number of games (F9)\n");
  printf ("  -a, --ai-player PLAYER   Set AI player (F10)\n");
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
=======
  printf ("  -h, --help                 Show this help message\n");
  printf ("  -V, --version              Show version information\n");
  printf ("  -v, --verbose              Enable verbose mode\n");
  printf ("  -d, --debug                Show debug messages\n");
  printf ("  -s, --seed                 Set random seed \n");
  printf ("  --open-game                Start an open game\n");
  printf ("  --max-games N              Set maximum number of games\n");
  printf (
      "  -a, --ai MODE              Set AI mode (e.g., minimax, random)\n");
  printf ("  --ai-time SECONDS          Set AI maximum thinking time\n");
  printf ("  --ai-expecti-depth DEPTH   Set ExpectiMinimax search depth\n");
>>>>>>> main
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
          config.debug = true;
          break;
        case 's':
          config.seed = (unsigned int)atoi (optarg);
          break;
        case 'o':
          config.open_game = true;
          break;
        case 'm':
          config.max_games = atoi (optarg);
          break;
        case 'a':
          if (optarg[1] != '\0'
              || (optarg[0] != 'n' && optarg[0] != 'N' && optarg[0] != 's'
                  && optarg[0] != 'S' && optarg[0] != 'e' && optarg[0] != 'E'
                  && optarg[0] != 'w' && optarg[0] != 'W' && optarg[0] != 'a'
                  && optarg[0] != 'A'))
            {
              fprintf (stderr,
                       "Error: Invalid AI player '%s'. Must be one of n, e, "
                       "s, w, a (case insensitive).\n",
                       optarg);
              exit (EXIT_FAILURE);
            }
          config.ai_player = optarg;
          break;
        case 't':
          config.ai_time = atoi (optarg);
          break;
        case 'e':
          config.ai_expecti_depth = atoi (optarg);
          break;
        case 'x':
          config.shuffle_algo = optarg;
          break;
        case 'g':
          config.gui = true;
          break;
        case 1001:
          config.ai_mode = optarg;
          break;
        case 1002:
          config.ai_pimc_samples = atoi (optarg);
          break;
        case 1003:
          config.ai_expecti_scoring = optarg;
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

  // L'option open-game n'est active qu'en mode debug
  if (!config.debug)
    {
      config.open_game = false;
    }

  if (config.gui)
    {
      printf ("GUI is not implemented yet.\n");
      return EXIT_SUCCESS;
    }

  if (config.server_port > 0 || config.daemon)
    {
      printf ("Network/Server is not implemented yet.\n");
      return EXIT_SUCCESS;
    }

  if (config.ai_mode || config.ai_expecti_scoring
      || config.ai_pimc_samples > 0)
    {
      printf ("Advanced AI features are not implemented yet.\n");
    }

  random_init (config.seed);

  printf ("Welcome to Bridge. Use -h for help.\n");

  return launch_cli (&config);
}