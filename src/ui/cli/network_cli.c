#include "ui/cli/network_cli.h"
#include "utils/utils.h"
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h> /* Pour close() et les constantes de descripteurs */

/* --- Implémentation des événements réseaux pour le CLI --- */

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
  // Utilisation directe de ton utilitaire !
  game->player_list[SOUTH].hand = hand;
  print_hand (hand);

  printf ("==============================\n\n");
}

void
cli_on_bid_received (direction_t player, bid_t bid, game_t *game)
{
  // On utilise ta fonction direction_to_string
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
  if (relative_player != SOUTH && player != game->dummy)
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
  printf ("\n[Serveur] %s\n>> ", msg);
  fflush (stdout); // Pour réafficher le prompt proprement
}

/* --- Initialisation --- */

int
start_cli_client (config_info_t *config, game_t *game)
{
  /* 1. On définit les réactions de la CLI (tes callbacks) */
  net_events_t cli_events = { .on_connected = cli_on_connected,
                              .on_hand_received = cli_on_hand_received,
                              .on_bid_received = cli_on_bid_received,
                              .on_card_played = cli_on_card_played,
                              .on_message = cli_on_message };

  /* 2. On se connecte via la nouvelle fonction simplifiée */
  /* (Elle remplit config->server_fd) */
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
      FD_SET (0, &read_fds);  /* Surveille le clavier */
      FD_SET (fd, &read_fds); /* Surveille le serveur */

      if (select (fd + 1, &read_fds, NULL, NULL, NULL) < 0)
        break;

      /* CAS A : Entrée clavier */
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

      /* CAS B : Message du serveur */
      if (FD_ISSET (fd, &read_fds))
        {
          /* C'EST ICI QUE LA MAGIE OPÈRE :
             On appelle net_process_incoming en lui passant cli_events.
             C'est elle qui va appeler cli_on_hand_received() etc. */
          if (net_process_incoming (config->server_fd, game, &cli_events,
                                    config)
              < 0)
            {
              printf ("\n[Lost connection with server]\n");
              break;
            }
        }
    }

  return 0;
}