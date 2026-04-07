#define _POSIX_C_SOURCE 200809L
#include "core/random.h"
#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/utils.h"
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
  printf ("  -a, --ai-player PLAYER   Set AI player (F10)\n");
  printf ("      --ai-time SEC        Set AI bounded time (F29)\n");
  printf ("      --turns-limit N      Set time limit per turn in blitz\n");
  printf ("  -b, --blitz              Enable blitz mode\n");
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
  static struct option long_options[] = { { "help", no_argument, 0, 'h' },
                                          { "version", no_argument, 0, 'V' },
                                          { "verbose", no_argument, 0, 'v' },
                                          { "debug", no_argument, 0, 'd' },
                                          { 0, 0, 0, 0 } };

  while ((opt = getopt_long (argc, argv, "hVvds:om:a:x:gt:e:b", long_options,
                             NULL))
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
        default:
          print_help ();
          return EXIT_FAILURE;
        }
    }

  // open-game is only active in debug mode
  if (!config.debug)
    {
      config.open_game = false;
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