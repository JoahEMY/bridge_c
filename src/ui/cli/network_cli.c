#include "ui/cli/network_cli.h"
#include "ui/utils/utils.h"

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
  // Pour tous les messages génériques (erreurs, infos, chat...)
  printf ("[SERVEUR] %s\n", msg);
}

/* --- Initialisation --- */

int
start_cli_client (config_info_t *config)
{
  // On câble (bind) nos fonctions spécifiques au CLI dans la structure réseau
  net_events_t cli_events = { .on_connected = cli_on_connected,
                              .on_hand_received = cli_on_hand_received,
                              .on_bid_received = cli_on_bid_received,
                              .on_card_played = cli_on_card_played,
                              .on_message = cli_on_message };

  // On lance la machine !
  return net_join_server (config->server_addr, config->server_port,
                          &cli_events, config);
}