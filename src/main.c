#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "core/random.h"
#include "ui/cli/cli.h"
#include "ui/utils/utils.h"

void
print_help ()
{
  printf ("Usage: bridge [options] [arguments]\n");
  printf ("Options:\n");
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
}

int
main (int argc, char *argv[])
{
  config_info_t config = { false, false, NULL, 0, false, 0, NULL, 0, 0 };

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
          { 0, 0, 0, 0 } };

  while ((opt = getopt_long (argc, argv, "hVvds:om:a:", long_options, NULL))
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
          config.ai_player = optarg;
          break;
        case 't':
          config.ai_time = atoi (optarg);
          break;
        case 'e':
          config.ai_expecti_depth = atoi (optarg);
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

  random_init (config.seed);

  printf ("Welcome to Bridge. Use -h for help.\n");

  return launch_cli (&config);
}