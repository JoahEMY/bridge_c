#define _POSIX_C_SOURCE 200809L

#include "core/random.h"
#include "network/client.h"
#include "network/server.h"
#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/i18n.h"
#include "ui/utils/utils.h"
#include <getopt.h>

#ifndef LOCALEDIR
#define LOCALEDIR "/usr/local/share/locale"
#endif

void
print_help ()
{
  printf (_ ("Usage: bridge [options]\n"));
  printf (_ ("Options:\n"));
  printf (_ ("  -h, --help               Show this help message\n"));
  printf (_ ("  -V, --version            Show version information\n"));
  printf (_ ("  -v, --verbose            Enable verbose mode\n"));
  printf (_ ("  -d, --debug              Show debug messages\n"));
  printf (_ ("  -s, --seed N             Set the random seed (F6)\n"));
  printf (_ ("  -o, --open-game          Start an open game (F8)\n"));
  printf (_ ("  -m, --max-games N        Maximum number of games (F9)\n"));
  printf (_ ("  -a, --ai-player PLAYERS  Set AI players (e.g., NES for North, "
             "East, South; A for all)\n"));
  printf (_ ("      --ai-time SEC        Set AI bounded time (F29)\n"));
  printf (_ (
      "      --ai-expecti-depth N Set ExpectiMinimax search depth (F32)\n"));
  printf (_ ("  -x, --shuffle ALGO       Set shuffle algorithm (F7)\n"));
  printf (
      _ ("  -g, --gui                Launch Graphical User Interface (F5)\n"));
  printf (
      _ ("      --ai-mode MODE       Set AI generic mode (F34, F35, etc.)\n"));
  printf (_ ("      --ai-pimc-samples N  Set AI PIMC samples count\n"));
  printf (
      _ ("      --ai-expecti-scoring SCORING Set AI expecti scoring mode\n"));
  printf (
      _ ("  -S, --server PORT        Start a server on given port (F38)\n"));
  printf (_ ("  -D, --daemon             Run server in daemon mode (F39)\n"));
  printf (_ ("  -j, --join ADDRESS:PORT  Join the server at ADDRESS and PORT "
             "(F39)\n"));
}

int
main (int argc, char *argv[])
{
  /* F3: Initialise i18n before any output */
  init_i18n (LOCALEDIR);

  config_info_t config = { 0 };

  // F2: Load config from ~/.bridgerc
  load_bridgerc (&config);

  init_symbols (&config);

  bool start_server = false;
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
          { "server", required_argument, 0, 'S' },
          { "daemon", no_argument, 0, 'D' },
          { "join", required_argument, 0, 'j' },
          { 0, 0, 0, 0 } };

  while ((opt = getopt_long (argc, argv,
                             "hVvds:om:a:x:gt:e:bS:Dj:", long_options, NULL))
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
          printf (_ ("Verbose mode enabled\n"));
          config.verbose = true;
          break;
        case 'd':
          printf (_ ("Showing debug messages\n"));
          config.settings.debug = true;
          break;
        case 's':
          config.settings.random_seed = (unsigned int)atoi (optarg);
          break;
        case 'o':
          printf (_ ("Showing all cards\n"));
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
                  fprintf (stderr,
                           _ ("Error: Invalid AI player '%s'. Each character "
                              "must be one of n, e, s, w, a (case "
                              "insensitive).\n"),
                           optarg);
                  exit (EXIT_FAILURE);
                }
            }
          free (config.ai_player);
          config.ai_player = strdup (optarg);
          if (!config.ai_player)
            {
              fprintf (stderr, _ ("Error: Memory allocation failed\n"));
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
        case 'S':
          config.server_port = atoi (optarg);
          start_server = true;
          break;
        case 'D':
          config.daemon = true;
          break;
        case 'j':
          parse_join_address (optarg, &config);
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

  if (config.server_addr)
    {
      int client_fd
          = net_join_server (config.server_addr, config.server_port, &config);

      if (client_fd < 0)
        {
          fprintf (stderr, _ ("[ERROR] : Can't connect to server.\n"));
          return EXIT_FAILURE;
        }

      config.server_fd = client_fd;
      if (config.verbose)
        {
          printf ("[INFO] Client mode activated. Target : %s on port %d\n",
                  config.server_addr, config.server_port);
        }
    }
  if (config.server_port > 0 || config.daemon)
    {
      printf (_ ("Network/Server is not implemented yet.\n"));
    }

  random_init (config.settings.random_seed);

  printf (_ ("Welcome to Bridge. Use -h for help.\n"));
  game_t *game = game_new ();

  if (start_server)
    {
      return net_server_start (&config, "local", game);
    }
  int ret;
  if (config.gui)
    {
      ret = launch_gui (&config, game);
    }
  else
    {
      ret = launch_cli (&config, game);
    }
  free_config (&config);
  return ret;
}
