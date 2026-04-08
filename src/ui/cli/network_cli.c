#include "ui/cli/network_cli.h"
#include "ui/utils/utils.h"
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
cli_on_hand_received (hand_t hand)
{
  printf ("\n==============================\n");
  printf ("         VOTRE MAIN\n");
  printf ("==============================\n");

  // Utilisation directe de ton utilitaire !
  print_hand (hand);

  printf ("==============================\n\n");
}

void
cli_on_bid_received (direction_t player, bid_t bid)
{
  // On utilise ta fonction direction_to_string
  printf ("[ENCHÈRE] %s annonce : ", direction_to_string (player));

  // Comme tu n'as pas de `print_bid` dans utils, on le gère ici
  if (bid.type == BID_PASS)
    printf ("PASSE\n");
  else if (bid.type == BID_DOUBLE)
    printf ("CONTRE\n");
  else if (bid.type == BID_REDOUBLE)
    printf ("SURCONTRE\n");
  else if (bid.type == BID_CALL)
    printf ("%d %s\n", bid.level, color_to_string (bid.strain));
}

void
cli_on_card_played (direction_t player, card_t card)
{
  printf ("[JEU] %s a joué : ", direction_to_string (player));

  // Utilisation directe de ton utilitaire !
  print_card (card);
}

void
cli_on_message (const char *msg)
{
  printf ("\n[Serveur] %s\n> ", msg);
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
  if (net_join_server (config->server_addr, config->server_port, config) < 0)
    {
      fprintf (stderr, "Error: Could not connect to server.\n");
      return -1;
    }

  int fd = config->server_fd;
  fd_set read_fds;

  printf ("Connected! Type your commands below.\n> ");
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
              /* On exécute la commande (qui appellera peut-être net_send_bid,
               * etc.) */
              int status = execute_command (line, &game, config);
              if (status == 2) /* Code pour quitter */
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
          if (net_process_incoming (fd, &cli_events, config) < 0)
            {
              printf ("\n[Lost connection with server]\n");
              break;
            }
        }
    }

  return 0;
}