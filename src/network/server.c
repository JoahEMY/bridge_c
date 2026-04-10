/**
 * @file server.c
 * @brief Functions for hosting and managing a bridge game server.
 */

#include "network/server.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include "core/bidding.h"
#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "utils/utils.h"

/* --- Internal Helpers --- */

void
shutdown_clients (client_t *clients, int size, config_info_t *config)
{
  if (config->verbose)
    printf ("[INFO-SRV] Shutting down all connected clients...\n");

  for (int i = 0; i < size; i++)
    {
      if (clients[i].ID != -1)
        {
          if (config->settings.debug)
            printf ("[DEBUG] Closing connection for client ID %d (FD %d)\n",
                    clients[i].ID, clients[i].FD);
          shutdown (clients[i].FD, SHUT_RDWR);
          close (clients[i].FD);
          clients[i].ID = -1;
        }
    }
}

void
register_new_client (client_t *clients, struct sockaddr_in *addr, int fd,
                     int size, config_info_t *config)
{
  for (int i = 0; i < size; i++)
    {
      if (clients[i].ID == -1)
        {
          clients[i].ID = i;
          clients[i].addr = *addr;
          clients[i].FD = fd;
          clients[i].status = 0;
          if (config->verbose)
            printf ("[INFO-SRV] New client registered in slot %d (FD %d)\n", i,
                    fd);
          break;
        }
    }
}

int
setup_tcp_server (config_info_t *config)
{
  int yes = 1;
  struct sockaddr_in server_addr;
  int tcp_s = socket (AF_INET, SOCK_STREAM, 0);
  if (tcp_s == -1)
    return -1;

  setsockopt (tcp_s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof (yes));

  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (config->server_port);
  server_addr.sin_addr.s_addr = INADDR_ANY;

  if (bind (tcp_s, (struct sockaddr *)&server_addr, sizeof (server_addr))
      == -1)
    {
      fprintf (stderr,
               "[ERROR] Bind failed on port %d. Port already in use?\n",
               config->server_port);
      return -1;
    }

  if (listen (tcp_s, 4) == -1)
    return -1;

  if (config->verbose)
    printf ("[INFO-SRV] TCP Server listening on port %d\n",
            config->server_port);

  return tcp_s;
}

int
setup_udp_broadcast (config_info_t *config)
{
  int bcast = 1;
  int udp_s = socket (AF_INET, SOCK_DGRAM, 0);
  if (udp_s == -1)
    return -1;

  setsockopt (udp_s, SOL_SOCKET, SO_BROADCAST, &bcast, sizeof (bcast));

  if (config->settings.debug)
    printf ("[DEBUG] UDP Broadcast socket initialized.\n");

  return udp_s;
}

/* --- Message Handling --- */
void
table_broadcast (bridge_table_t *table, const char *msg, config_info_t *config)
{
  if (config && config->settings.debug)
    printf ("[DEBUG-SRV] Broadcasting: %s", msg);

  for (int i = 0; i < 4; i++)
    {
      if (table->player_fds[i] > 0)
        send (table->player_fds[i], msg, strlen (msg), 0);
    }
}

void
broadcast_final_contract (bridge_table_t *table)
{
  // On récupère les infos dans table->game
  int level = table->game->contract_level;
  int strain = table->game->trump;
  int declarer = table->game->declarer;

  char msg[128];
  // Format : "FINAL_CONTRACT <joueur_idx> <niveau> <couleur>"
  snprintf (msg, sizeof (msg), "FINAL_CONTRACT %d %d %d\n", declarer, level,
            strain);

  table_broadcast (table, msg, NULL);
}

void
broadcast_dummy_hand (bridge_table_t *table)
{
  hand_t dummy_hand = table->game->player_list[table->game->dummy].hand;

  // On réutilise ta logique de net_send_hand mais pour un broadcast
  char buffer[512];
  int offset = snprintf (buffer, sizeof (buffer), "UPDATE_DUMMY %d",
                         table->game->dummy);

  for (int c = 0; c < 4; c++)
    {
      for (int v = 2; v <= 14; v++)
        {
          if (dummy_hand.suits[c] & card_to_bit (v))
            {
              offset += snprintf (buffer + offset, sizeof (buffer) - offset,
                                  " %d %d", v, c);
            }
        }
    }
  strcat (buffer, "\n");
  table_broadcast (table, buffer, NULL);
}

void
on_phase_changed_broadcast (game_phase_t old, game_phase_t new, void *data)
{
  bridge_table_t *table = (bridge_table_t *)data;

  // Transition précise : de BIDDING vers PLAY
  if (old == PHASE_BIDDING && new == PHASE_PLAY)
    {
      // C'est le moment idéal pour :
      // 1. Envoyer le contrat final à tout le monde
      broadcast_final_contract (table);

      // 2. Révéler la main du mort
      broadcast_dummy_hand (table);
    }
  if (new == PHASE_FINISHED)
    {
      table_broadcast (table, "GAME_OVER\n", NULL);
    }
}

/* ---  Sub-Handler : Dealing Phase ---*/
void
net_send_hand (int client_fd, hand_t hand, config_info_t *config)
{
  char buffer[512];
  int offset = 0;

  offset += snprintf (buffer + offset, sizeof (buffer) - offset, "HAND_DATA");

  // On parcourt les 4 couleurs (0 à 3)
  for (int c = 0; c < 4; c++)
    {
      // On parcourt les 13 valeurs possibles (de 2 au As qui vaut 14)
      for (int v = 2; v <= 14; v++)
        {
          if (hand.suits[c] & card_to_bit (v))
            {
              offset += snprintf (buffer + offset, sizeof (buffer) - offset,
                                  " %d %d", v, c);
            }
        }
    }

  strcat (buffer, "\n"); // Fin du message
  send (client_fd, buffer, strlen (buffer), 0);
  if (config->settings.debug)
    {
      printf ("[DEBUG] Sending at player fd %d their hand : %s\n", client_fd,
              buffer);
    }
}

/* --- SubHandler : Bidding Phase --- */
bool
process_bidding (bridge_table_t *table, int player_idx, char *cmd, int level,
                 int suit, config_info_t *config, const char *broadcast_msg)
{
  game_t *game = table->game;
  bid_t bid;

  if (strcmp (cmd, "BID_CALL") == 0)
    bid = (bid_t){ player_idx, BID_CALL, level, suit };
  else if (strcmp (cmd, "BID_PASS") == 0)
    bid = (bid_t){ player_idx, BID_PASS, 0, UNKNOWN_SUIT };
  else if (strcmp (cmd, "BID_DOUBLE") == 0)
    bid = (bid_t){ player_idx, BID_DOUBLE, 0, UNKNOWN_SUIT };
  else if (strcmp (cmd, "BID_REDOUBLE") == 0)
    bid = (bid_t){ player_idx, BID_REDOUBLE, 0, UNKNOWN_SUIT };
  else
    {
      printf ("[ERROR-SRV] : Bid not recognized\n");
      return false;
    }

  // 1. Validation AVANT mutation (empêche les tricheurs/erreurs)
  if (!bidding_is_valid (game->bids, game->bid_count, bid))
    return false;

  // 2. Broadcast de l'action légale AVANT le changement de phase
  table_broadcast (table, broadcast_msg, config);

  if (config->settings.debug)
    {
      printf ("[DEBUG] Bid '%s'(%d) by %d\n", cmd, bid.type, player_idx);
    }

  // 3. Application de l'enchère (C'est ici que FINAL_CONTRACT partira si c'est
  // le 3ème Pass)
  return game_add_bid (game, bid);
}

/* --- Sub-Handler : Playing Phase --- */
bool
process_play (bridge_table_t *table, int player_idx, int value, int suit,
              config_info_t *config, const char *broadcast_msg)
{
  game_t *game = table->game;
  card_t card = card_create (suit, value);

  // 1. Validation AVANT mutation
  if (!game_is_legal_move (game, player_idx, card))
    return false;

  // 2. Broadcast de la carte jouée
  table_broadcast (table, broadcast_msg, config);

  if (config->settings.debug)
    {
      printf ("[DEBUG] Played %d of %d by %d\n", value, suit, player_idx);
    }

  // 3. Application de la carte (C'est ici que la logique de fin de pli
  // s'active)
  return game_play_card (game, player_idx, card);
}

/* --- Main Handdler --- */
void
server_handle_player_action (bridge_table_t *table, int player_idx, char *msg,
                             config_info_t *config)
{
  game_t *game = table->game;
  int fd = table->player_fds[player_idx];

  if (player_idx != game->current_player)
    {
      send (fd, "ERROR_NOT_YOUR_TURN\n", 20, 0);
      return;
    }

  char cmd[32];
  int v1 = 0, v2 = 0;
  sscanf (msg, "%31s %d %d", cmd, &v1, &v2);

  // On prépare le message
  char broadcast_msg[256];
  snprintf (broadcast_msg, sizeof (broadcast_msg), "UPDATE_%s %d %d %d\n", cmd,
            player_idx, v1, v2);

  bool success = false;
  if (game->phase == PHASE_BIDDING && strncmp (cmd, "BID_", 4) == 0)
    {
      // On passe la table et le message au sous-handler
      success = process_bidding (table, player_idx, cmd, v1, v2, config,
                                 broadcast_msg);
    }
  else if (game->phase == PHASE_PLAY && strcmp (cmd, "PLAY") == 0)
    {
      success
          = process_play (table, player_idx, v1, v2, config, broadcast_msg);
    }

  if (!success)
    {
      send (fd, "ERROR_INVALID_MOVE\n", 19, 0);
    }
}

/* --- Main Server Loop --- */

void
table_start_game (bridge_table_t *table, config_info_t *config)
{
  if (config && config->verbose)
    printf ("[INFO-SRV] 4 players connected. Starting the game!\n");

  table->game_started = true;

  // 1. Initialize central game logic
  game_deal (table->game);

  for (int i = 0; i < 4; i++)
    {
      if (config->settings.debug)
        printf ("[SERVER] Hand sent to player %d (FD %d)\n", i,
                table->player_fds[i]);

      net_send_hand (table->player_fds[i], table->game->player_list[i].hand,
                     config);
    }

  // Notify everyone
  table_broadcast (table, "GAME_START\n", config);
}

// static void
// handle_new_connection (int tcp_s, client_t *clients, int client_max,
//                        int *players_seated, bridge_table_t *table,
//                        config_info_t *config)
// {
//   struct sockaddr_in client_addr;
//   socklen_t len = sizeof (client_addr);
//   int new_fd = accept (tcp_s, (struct sockaddr *)&client_addr, &len);
//
//   if (new_fd == -1)
//     return;
//
//   register_new_client (clients, &client_addr, new_fd, client_max, config);
//
//   // Seat the player if there is room
//   if (*players_seated < 4)
//     {
//       int id = *players_seated;
//       table->game->player_list[id].client_fd = new_fd;
//
//       char id_msg[32];
//       sprintf (id_msg, "YOUR_ID %d\n", id);
//       send (new_fd, id_msg, strlen (id_msg), 0);
//
//       (*players_seated)++;
//
//       // Check if we can start
//       if (*players_seated == 4)
//         {
//           table_start_game (table, config);
//         }
//     }
// }

/**
 * @brief Clears and fills the fd_set with the server socket and all active
 * clients.
 * @return The maximum file descriptor value (needed for select).
 */
// static int
// prepare_fd_set (fd_set *read_fds, int tcp_s, client_t *clients, int
// client_max)
// {
//   FD_ZERO (read_fds);
//   FD_SET (tcp_s, read_fds);
//   int max_fd = tcp_s;
//
//   for (int i = 0; i < client_max; i++)
//     {
//       if (clients[i].ID != -1)
//         {
//           FD_SET (clients[i].FD, read_fds);
//           if (clients[i].FD > max_fd)
//             max_fd = clients[i].FD;
//         }
//     }
//   return max_fd;
// }
//
// static void
// send_discovery_broadcast (int udp_s, char *server_name, config_info_t
// *config)
// {
//   struct sockaddr_in broadcast_addr;
//   memset (&broadcast_addr, 0, sizeof (broadcast_addr));
//   broadcast_addr.sin_family = AF_INET;
//   broadcast_addr.sin_port = htons (12346); // Discovery port
//   broadcast_addr.sin_addr.s_addr = inet_addr ("255.255.255.255");
//
//   char udp_msg[256];
//   snprintf (udp_msg, sizeof (udp_msg), "%s %d", server_name,
//             config->server_port);
//
//   sendto (udp_s, udp_msg, strlen (udp_msg) + 1, 0,
//           (struct sockaddr *)&broadcast_addr, sizeof (broadcast_addr));
//
//   if (config->settings.debug)
//     printf ("[DEBUG] UDP Discovery broadcast sent: %s\n", udp_msg);
// }

void
table_handle_disconnect (bridge_table_t *table, int player_idx,
                         config_info_t *config)
{
  if (config && config->verbose)
    printf ("[INFO-SRV] Player %d (FD: %d) disconnected.\n", player_idx,
            table->player_fds[player_idx]);

  close (table->player_fds[player_idx]);
  table->player_fds[player_idx] = 0;
  table->players_connected--;

  if (table->game_started)
    {
      table_broadcast (table, "GAME_ABORT DISCONNECT\n", config);
      table->game_started = false;
    }
}

int
net_server_start (config_info_t *config, char *server_name, game_t *game)
{
  int server_fd, max_fd;
  struct sockaddr_in address;
  fd_set readfds;

  // 1. Setup the table
  bridge_table_t table;
  memset (&table, 0, sizeof (bridge_table_t));
  table.game = game;

  game->on_phase_change = on_phase_changed_broadcast;
  game->phase_change_data = &table;

  // 2. Setup Server Socket
  if ((server_fd = socket (AF_INET, SOCK_STREAM, 0)) == 0)
    {
      perror ("[ERROR-SRV] Socket failed");
      return -1;
    }

  // Force port reuse
  int opt = 1;
  setsockopt (server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof (opt));

  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons (config->server_port);

  if (bind (server_fd, (struct sockaddr *)&address, sizeof (address)) < 0)
    {
      perror ("[ERROR-SRV] Bind failed");
      return -1;
    }

  if (listen (server_fd, 4) < 0)
    {
      perror ("[ERROR-SRV] Listen failed");
      return -1;
    }

  if (config->verbose)
    printf ("[INFO-SRV] Server '%s' listening on port %d. Waiting for "
            "players...\n",
            server_name, config->server_port);

  // 3. Multiplexing Loop
  while (1)
    {
      FD_ZERO (&readfds);
      FD_SET (server_fd, &readfds);
      max_fd = server_fd;

      // Add connected clients to the set
      for (int i = 0; i < 4; i++)
        {
          int sd = table.player_fds[i];
          if (sd > 0)
            FD_SET (sd, &readfds);
          if (sd > max_fd)
            max_fd = sd;
        }

      if (select (max_fd + 1, &readfds, NULL, NULL, NULL) < 0)
        continue;

      // A. Handle New Connections
      if (FD_ISSET (server_fd, &readfds))
        {
          int new_socket;
          int addrlen = sizeof (address);
          if ((new_socket = accept (server_fd, (struct sockaddr *)&address,
                                    (socklen_t *)&addrlen))
              >= 0)
            {
              if (table.players_connected < 4)
                {
                  // Find empty seat
                  for (int i = 0; i < 4; i++)
                    {
                      if (table.player_fds[i] == 0)
                        {
                          table.player_fds[i] = new_socket;
                          char welcome[32];
                          snprintf (welcome, sizeof (welcome), "WELCOME %d\n",
                                    i);
                          send (new_socket, welcome, strlen (welcome), 0);
                          table.game->player_list[i].client_fd = new_socket;
                          table.players_connected++;
                          if (config->settings.debug)
                            printf ("[DEBUG-SRV] Player seated at pos %d (FD: "
                                    "%d)\n",
                                    i, new_socket);
                          break;
                        }
                    }
                  // Start game if full
                  if (table.players_connected == 4 && !table.game_started)
                    {
                      table_start_game (&table, config);
                    }
                }
              else
                {
                  send (new_socket, "ERROR TABLE_FULL\n", 17, 0);
                  close (new_socket);
                }
            }
        }

      // B. Handle Client Messages
      for (int i = 0; i < 4; i++)
        {
          int sd = table.player_fds[i];
          if (sd > 0 && FD_ISSET (sd, &readfds))
            {
              char buffer[1024] = { 0 };
              int ret = recv (sd, buffer, sizeof (buffer) - 1, 0);
              if (ret <= 0)
                {
                  table_handle_disconnect (&table, i, config);
                }
              else
                {
                  buffer[ret] = '\0';
                  if (strcmp (buffer, "CLIENT: PING") == 0)
                    {
                      printf ("%s \n", buffer);
                      send (game->player_list[i].client_fd, "SERVEUR: PONG ",
                            14, 0);
                      printf ("SERVEUR: PONG \n");
                    }
                  if (strcmp (buffer, "CLIENT: QUIT") == 0)
                    {
                      buffer[ret] = '\0';
                      printf ("%s \n", buffer);
                      send (game->player_list[i].client_fd, "SERVEUR: BYE", 12,
                            0);
                      printf ("SERVER: BYE \n");
                    }
                  else
                    {
                      server_handle_player_action (&table, i, buffer, config);
                    }
                }
            }
        }
    }
  return 0;
}

int
net_server_status (client_t *client, int FD, char port[6], int size,
                   int nb_game)
{
  char buffer[1024];
  strcpy (buffer, "port:");
  strcat (buffer, port);
  char tempbuff[32];
  int nb_client = 0;
  for (int i = 0; i < size; i++)
    {
      if (client[i].ID != -1)
        nb_client++;
    }
  sprintf (tempbuff, " client count:%d ", nb_client);
  strcat (buffer, tempbuff);
  sprintf (tempbuff, "games in progress: %d", nb_game);
  strcat (buffer, tempbuff);
  int ret;
  ret = send (FD, buffer, sizeof (buffer) + 1, 0);
  if (ret == -1)
    return -1;
  return 0;
}

// F40
int
net_transmit_invitation (struct sockaddr_in client_ip)
{
  (void)client_ip;
  return 0;
}

int
net_send_player_history (struct sockaddr_in client_ip)
{
  (void)client_ip;
  return 0;
}

int
net_transmit_invit_answer (struct sockaddr_in client_ip)
{
  (void)client_ip;
  return 0;
}

int
net_set_status (int ID)
{
  (void)ID;
  return 0;
}

void
net_update_player_history (struct sockaddr_in client_ip, char *arg, int value,
                           bool incremente)
{
  (void)client_ip;
  (void)arg;
  (void)value;
  (void)incremente;
}
