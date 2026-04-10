#include "ui/cli/network_cli.h"
#include "utils/utils.h"
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h> /* For close() and file descriptor constants */

/* --- Implementation of network events for the CLI --- */

void
cli_on_connected (int fd)
{
  printf ("\n[CLI] Connecté avec succès au serveur ! (Socket: %d)\n", fd);
  printf ("[CLI] En attente que la table soit complète...\n");
}

void
cli_on_hand_received (hand_t hand, game_t *game)
{
  printf ("\n==============================\n");
  printf ("         YOUR HAND\n");
  printf ("==============================\n");
  // Direct use of the utility function!
  game->player_list[game->me_absolute].hand = hand;
  print_hand (hand);

  printf ("==============================\n\n");
}

void
cli_on_bid_received (direction_t player, bid_t bid, game_t *game)
{
  // Use the direction_to_string function
  if (game_add_bid (game, bid))
    {
      printf ("[NET] %s bid %s\n",
              relative_direction_to_string (
                  get_relative_position (player, game->me_absolute)),
              bid_to_string (bid));
    }
}

void
cli_on_card_played (direction_t player, card_t card, game_t *game)
{
  direction_t relative_player
      = get_relative_position (player, game->me_absolute);
  if (player != game->me_absolute && player != game->dummy)
    {
      player_add_card (&game->player_list[player], card);
    }
  if (game_play_card (game, player, card))
    {
      printf ("[NET] %s played %d of %s\n",
              relative_direction_to_string (relative_player), card.value,
              color_to_string (card.color));
    }
}

void
cli_on_message (const char *msg)
{
  printf ("\n[Serveur] %s\n ", msg);
  fflush (stdout); // Pour réafficher le prompt proprement
}

/* --- Initialisation --- */

int
start_cli_client (config_info_t *config, game_t *game)
{
  /* 1. Define the CLI's reactions (callbacks) */
  net_events_t cli_events = { .on_connected = cli_on_connected,
                              .on_hand_received = cli_on_hand_received,
                              .on_bid_received = cli_on_bid_received,
                              .on_card_played = cli_on_card_played,
                              .on_message = cli_on_message };

  /* 2. Connect via the simplified function */
  /* (It fills config->server_fd) */
  if (net_join_server (config->server_addr, config->server_port, &cli_events,
                       config)
      < 0)
    {
      fprintf (stderr, "Error: Could not connect to server.\n");
      return -1;
    }

  int fd = config->server_fd;
  fd_set read_fds;

  fflush (stdout);

  /* 3. La boucle de multiplexage (select) */
  while (1)
    {
      FD_ZERO (&read_fds);
      FD_SET (0, &read_fds);  /* Watch stdin */
      FD_SET (fd, &read_fds); /* Watch the server */

      if (select (fd + 1, &read_fds, NULL, NULL, NULL) < 0)
        break;

      /* CASE A: Keyboard input */
      if (FD_ISSET (0, &read_fds))
        {
          char line[256];
          if (fgets (line, sizeof (line), stdin))
            {
              line[strcspn (line, "\n")] = 0;

              int status = execute_command (line, &game, config);
              if (status == 2)
                break;

              printf (">> ");
              fflush (stdout);
            }
        }

      /* CASE B: Server message */
      if (FD_ISSET (fd, &read_fds))
        {
          /* THIS IS WHERE THE MAGIC HAPPENS:
             We call net_process_incoming passing cli_events.
             It will call cli_on_hand_received() etc. */
          if (net_process_incoming (config->server_fd, game, &cli_events,
                                    config)
              < 0)
            {
              printf ("\n[Lost connection with server]\n");
              break;
            }

          if (!config->local_ai_mode)
            {
              printf (">> ");
              fflush (stdout);
            }
        }
    }

  return 0;
}