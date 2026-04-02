#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "ui/cli/cli.h"
#include "network/server.h"
#include "network/client.h"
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
  init_symbols ();

  int opt, ret;
  static struct option long_options[] = { { "help", no_argument, 0, 'h' },
                                          { "version", no_argument, 0, 'V' },
                                          { "verbose", no_argument, 0, 'v' },
                                          { "server", no_argument, 0, 's' },
                                          { "join", no_argument, 0, 'j' },
                                          { "serverlist", no_argument, 0, 'S' },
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
          printf ("Showingvoid debug messages\n");
          config.debug = true;
          break;
        case 'j':
          ret = net_join_server("127.0.0.1", 12345);
          if(ret == -1) return -1;
          break;
        case 's':
          ret = net_server_start((uint16_t)12345,"local");
          if(ret == -1) return -1;
          break;
        case 'S':
          ret = net_server_list();
          if(ret == -1) return -1;
          break;
        default:
          print_help (argv[0]);
          return EXIT_FAILURE;
        }
    }

  printf ("Welcome to Bridge. Use -h for help.\n");

  return launch_cli (config);
}