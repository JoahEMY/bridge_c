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
}

int
main (int argc, char *argv[])
{
  config_info_t config = { false, false, NULL };
  init_symbols (&config);
  random_init (0);

  int opt;
  static struct option long_options[] = { { "help", no_argument, 0, 'h' },
                                          { "version", no_argument, 0, 'V' },
                                          { "verbose", no_argument, 0, 'v' },
                                          { "debug", no_argument, 0, 'd' },
                                          { 0, 0, 0, 0 } };

  while ((opt = getopt_long (argc, argv, "hVvd", long_options, NULL)) != -1)
    {
      switch (opt)
        {
        case 'h':
          print_help (argv[0]);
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
          print_help (argv[0]);
          return EXIT_FAILURE;
        }
    }

  printf ("Welcome to Bridge. Use -h for help.\n");

  return launch_cli (&config);
}