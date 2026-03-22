#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/utils.h"

void
print_help ()
{
  printf ("Usage: bridge [options] [arguments]\n");
  printf ("Options:\n");
  printf ("  -h, --help     Show this help message\n");
  printf ("  -V, --version  Show version information\n");
  printf ("  -v, --verbose  Enable verbose mode\n");
  printf ("  -d, --debug    Show debug messages\n");
}

int
main (int argc, char *argv[])
{
  config_info_t config = { false, false, NULL };
  init_symbols (&config);
  bool graphic_mode = false;

  int opt;
  static struct option long_options[] = {
    { "help", no_argument, 0, 'h' },    { "version", no_argument, 0, 'V' },
    { "verbose", no_argument, 0, 'v' }, { "debug", no_argument, 0, 'd' },
    { "gui", no_argument, 0, 'g' },     { 0, 0, 0, 0 }
  };

  while ((opt = getopt_long (argc, argv, "hVvdg", long_options, NULL)) != -1)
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
        case 'g':
          printf ("----- GRAPHIC MODE ENABLED -----\n");
          graphic_mode = true;
          break;
        default:
          print_help (argv[0]);
          return EXIT_FAILURE;
        }
    }

  if (graphic_mode)
    {
      return launch_gui (&config);
    }
  printf ("Welcome to Bridge. Use -h for help.\n");

  return launch_cli (&config);
}