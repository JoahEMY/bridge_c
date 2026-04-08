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

#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/utils.h"

/* --- Internal Helpers --- */

void
shutdown_clients (client_t *clients, int size, config_info_t *config)
{
  if (config->verbose)
    printf ("[INFO] Shutting down all connected clients...\n");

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
            printf ("[INFO] New client registered in slot %d (FD %d)\n", i,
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
    printf ("[INFO] TCP Server listening on port %d\n", config->server_port);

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
broadcast_message (game_t *game, const char *msg, config_info_t *config)
{
  if (config->settings.debug)
    printf ("[DEBUG] Broadcasting to all: %s", msg);

  for (int i = 0; i < 4; i++)
    {
      int client_fd = game->player_list[i].client_fd;
      if (client_fd >= 0)
        {
          send (client_fd, msg, strlen (msg), 0);
        }
    }
}

/* --- Sous-Handler : Commandes Système (PING, QUIT...) --- */
static void
handle_system_command (int fd, char *buffer, int client_idx,
                       config_info_t *config)
{
  if (strcmp (buffer, "CLIENT: PING") == 0)
    {
      send (fd, "SERVER: PONG\n", 13, 0);
    }
  else if (strcmp (buffer, "CLIENT: QUIT") == 0)
    {
      if (config->verbose)
        printf ("[INFO] Client %d is leaving.\n", client_idx);
      send (fd, "SERVER: BYE\n", 12, 0);
    }
}

/* ---  Sub-Handler : Dealing Phase ---*/
/**
 * @brief Sends a player's hand to their client by extracting cards from
 * bitboards.
 * * Since player->hand.suits[4] uses bitboards, we iterate through each suit
 * and each possible bit (value) to reconstruct the cards for the network
 * message.
 */
static void
send_private_hand (int client_fd, direction_t player_id, game_t *game,
                   config_info_t *config)
{
  char buffer[1024]; // Larger buffer to be safe
  int offset = sprintf (buffer, "HAND ");

  player_t *player = &game->player_list[player_id];

  // 1. Iterate through each of the 4 colors (CLUBS, DIAMONDS, HEARTS, SPADES)
  for (int color = 0; color < 4; color++)
    {
      uint16_t suit_board = player->hand.suits[color];

      // 2. Iterate through each bit (0 to 12, representing values 2 to 14/Ace)
      for (int val_idx = 0; val_idx < 13; val_idx++)
        {
          // Check if the bit at position 'val_idx' is set to 1
          if ((suit_board >> val_idx) & 1)
            {
              int card_value
                  = val_idx + 2; // Bit 0 is value 2, Bit 12 is value 14

              /* Append the card data to the string.
               * Format: "value color " */
              offset += sprintf (buffer + offset, "%d %d ", card_value, color);
            }
        }
    }

  strcat (buffer, "\n");

  if (config->settings.debug)
    printf ("[DEBUG] Sending bitboard-extracted hand to %s (FD %d): %s",
            direction_to_string (player_id), client_fd, buffer);

  send (client_fd, buffer, strlen (buffer), 0);
}

/* --- SubHandler : Bidding Phase --- */
static void
handle_bidding_command (int fd, direction_t player, char *buffer, game_t *game,
                        config_info_t *config)
{
  if (player != game->current_player)
    {
      send (fd, "ERROR_NOT_YOUR_TURN\n", 20, 0);
      return;
    }

  bid_t bid;
  bool parsed = false;

  if (strncmp (buffer, "BID_CALL", 8) == 0)
    {
      int lv, st;
      if (sscanf (buffer, "BID_CALL %d %d", &lv, &st) == 2)
        {
          bid = (bid_t){ .type = BID_CALL, .level = lv, .strain = st };
          parsed = true;
        }
    }
  else if (strcmp (buffer, "BID_PASS") == 0)
    {
      bid = (bid_t){ .type = BID_PASS };
      parsed = true;
    }
  else if (strcmp (buffer, "BID_DOUBLE") == 0)
    {
      bid = (bid_t){ .type = BID_DOUBLE };
      parsed = true;
    }
  else if (strcmp (buffer, "BID_REDOUBLE") == 0)
    {
      bid = (bid_t){ .type = BID_REDOUBLE };
      parsed = true;
    }

  if (parsed && game_add_bid (game, bid))
    {
      char out[128];
      snprintf (out, sizeof (out), "UPDATE_BID %d %s\n", player, buffer);
      broadcast_message (game, out, config);
    }
  else
    {
      send (fd, "ERROR_INVALID_BID\n", 18, 0);
    }
}

/* --- Sub-Handler : Playing Phase --- */
static void
handle_play_command (int fd, direction_t player, char *buffer, game_t *game,
                     config_info_t *config)
{
  if (player != game->current_player)
    {
      send (fd, "ERROR_NOT_YOUR_TURN\n", 20, 0);
      return;
    }

  int val, col;
  if (sscanf (buffer, "PLAY %d %d", &val, &col) == 2)
    {
      card_t card = { .value = val, .color = col };
      if (game_play_card (game, player, card))
        {
          char out[64];
          sprintf (out, "UPDATE_PLAY %d %d\n", val, col);
          broadcast_message (game, out, config);
        }
      else
        {
          send (fd, "ERROR_INVALID_MOVE\n", 19, 0);
        }
    }
}

/* --- Main Handdler --- */
void
handle_client_message (client_t *clients, int client_idx, char *buffer,
                       int bytes_read, game_t *game, config_info_t *config)
{
  buffer[bytes_read] = '\0';
  int fd = clients[client_idx].FD;

  // 1. Identification du joueur
  direction_t player = UNKNOWN_DIRECTION;
  for (int i = 0; i < 4; i++)
    {
      if (game->player_list[i].client_fd == fd)
        {
          player = i;
          break;
        }
    }

  if (config->settings.debug)
    printf ("[DEBUG] From %d: %s\n", fd, buffer);

  // 2. Aiguillage selon le type de message
  if (strncmp (buffer, "CLIENT:", 7) == 0)
    {
      handle_system_command (fd, buffer, client_idx, config);
    }
  else if (player != -1)
    {
      // Commandes de jeu (seulement pour les joueurs assis)
      if (game->phase == PHASE_BIDDING)
        {
          handle_bidding_command (fd, player, buffer, game, config);
        }
      else if (game->phase == PHASE_PLAY)
        {
          handle_play_command (fd, player, buffer, game, config);
        }
    }
}

/* --- Main Server Loop --- */

/**
 * @brief Deals cards and notifies all clients that the game starts.
 */
static void
start_bridge_game (game_t *game, config_info_t *config)
{
  if (config->verbose)
    printf ("[INFO] Table full! Dealing cards and starting game.\n");

  // 1. Logic: Deal the cards (Server's copy)
  game_deal (game);

  // 2. Network: Broadcast the start info
  char start_msg[128];
  snprintf (start_msg, sizeof (start_msg), "GAME_START dealer=%d current=%d\n",
            game->dealer, game->current_player);
  broadcast_message (game, start_msg, config);

  // 3. Network: Send private hands using the bitboard extraction
  for (int p = 0; p < 4; p++)
    {
      send_private_hand (game->player_list[p].client_fd, (direction_t)p, game,
                         config);
    }
}

static void
handle_new_connection (int tcp_s, client_t *clients, int client_max,
                       int *players_seated, game_t *game,
                       config_info_t *config)
{
  struct sockaddr_in client_addr;
  socklen_t len = sizeof (client_addr);
  int new_fd = accept (tcp_s, (struct sockaddr *)&client_addr, &len);

  if (new_fd == -1)
    return;

  register_new_client (clients, &client_addr, new_fd, client_max, config);

  // Seat the player if there is room
  if (*players_seated < 4)
    {
      int id = *players_seated;
      game->player_list[id].client_fd = new_fd;

      char id_msg[32];
      sprintf (id_msg, "YOUR_ID %d\n", id);
      send (new_fd, id_msg, strlen (id_msg), 0);

      (*players_seated)++;

      // Check if we can start
      if (*players_seated == 4)
        {
          start_bridge_game (game, config);
        }
    }
}

/**
 * @brief Clears and fills the fd_set with the server socket and all active
 * clients.
 * @return The maximum file descriptor value (needed for select).
 */
static int
prepare_fd_set (fd_set *read_fds, int tcp_s, client_t *clients, int client_max)
{
  FD_ZERO (read_fds);
  FD_SET (tcp_s, read_fds);
  int max_fd = tcp_s;

  for (int i = 0; i < client_max; i++)
    {
      if (clients[i].ID != -1)
        {
          FD_SET (clients[i].FD, read_fds);
          if (clients[i].FD > max_fd)
            max_fd = clients[i].FD;
        }
    }
  return max_fd;
}

/**
 * @brief Sends a UDP broadcast packet so clients can discover the server.
 */
static void
send_discovery_broadcast (int udp_s, char *server_name, config_info_t *config)
{
  struct sockaddr_in broadcast_addr;
  memset (&broadcast_addr, 0, sizeof (broadcast_addr));
  broadcast_addr.sin_family = AF_INET;
  broadcast_addr.sin_port = htons (12346); // Discovery port
  broadcast_addr.sin_addr.s_addr = inet_addr ("255.255.255.255");

  char udp_msg[256];
  snprintf (udp_msg, sizeof (udp_msg), "%s %d", server_name,
            config->server_port);

  sendto (udp_s, udp_msg, strlen (udp_msg) + 1, 0,
          (struct sockaddr *)&broadcast_addr, sizeof (broadcast_addr));

  if (config->settings.debug)
    printf ("[DEBUG] UDP Discovery broadcast sent: %s\n", udp_msg);
}

/**
 * @brief Checks each client for activity and handles incoming messages or
 * disconnections.
 */
static void
process_client_activity (client_t *clients, int client_max, fd_set *read_fds,
                         game_t *game, config_info_t *config)
{
  char buffer[1024];
  for (int i = 0; i < client_max; i++)
    {
      if (clients[i].ID != -1 && FD_ISSET (clients[i].FD, read_fds))
        {
          int ret = recv (clients[i].FD, buffer, sizeof (buffer) - 1, 0);

          if (ret <= 0)
            {
              if (config->verbose)
                printf ("[INFO] Client %d disconnected.\n", i);
              close (clients[i].FD);
              clients[i].ID = -1;
            }
          else
            {
              handle_client_message (clients, i, buffer, ret, game, config);
            }
        }
    }
}

int
net_server_start (config_info_t *config, char *server_name, game_t *game)
{
  int client_max = 10;
  client_t clients[client_max];
  int players_seated = 0;
  for (int i = 0; i < 10; i++)
    clients[i].ID = -1;

  int tcp_s = setup_tcp_server (config);
  int udp_s = setup_udp_broadcast (config);
  if (tcp_s == -1 || udp_s == -1)
    return -1;

  int timeout_count = 0;

  while (timeout_count < 10)
    {
      fd_set read_fds;
      int max_fd = prepare_fd_set (&read_fds, tcp_s, clients,
                                   10); // Optionnel: isoler ça aussi

      struct timeval timeout = { 10, 0 };
      int activity = select (max_fd + 1, &read_fds, NULL, NULL, &timeout);

      if (activity == 0) // Timeout: Broadcast UDP
        {
          send_discovery_broadcast (udp_s, server_name, config);
          timeout_count++;
        }
      else if (activity > 0 && FD_ISSET (tcp_s, &read_fds)) // New Client
        {
          timeout_count = 0;
          handle_new_connection (tcp_s, clients, 10, &players_seated, game,
                                 config);
        }
      else if (activity > 0) // Existing Clients
        {
          timeout_count = 0;
          process_client_activity (clients, 10, &read_fds, game, config);
        }
    }

  shutdown_clients (clients, client_max, config);
  close (tcp_s);
  close (udp_s);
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
      if (client[0].ID != -1)
        nb_client++;
    }
  sprintf (tempbuff, " nombre de client:%d ", nb_client);
  strcat (buffer, tempbuff);
  sprintf (tempbuff, "nombre de partie en cours: %d", nb_game);
  strcat (buffer, tempbuff);
  int ret;
  ret = send (FD, buffer, sizeof (buffer) + 1, 0);
  if (ret == -1)
    return -1;
  return 0;
}

// void
// handle_client_message (int client_fd, char *message, game_t *server_game)
// {
//   char command[16];

//   // On extrait la commande (le premier mot)
//   sscanf (message, "%s", command);

//   if (strcmp (command, "PLAY") == 0)
//     {
//       int val, col;
//       // On extrait les arguments : "PLAY 14 3" -> val=14, col=3
//       sscanf (message, "PLAY %d %d", &val, &col);

//       card_t card = { .value = val, .color = col };

//       // --- C'est ici qu'on utilise tes fonctions "normales" ! ---
//       // Le serveur vérifie si le coup est légal selon SON instance du jeu
//       if (game_play_card (server_game, server_game->current_player, card))
//         {
//           // Si c'est valide, on prévient TOUT LE MONDE
//           broadcast_move (server_game, "UPDATE_PLAY", val, col);
//         }
//       else
//         {
//           // Si c'est triché ou impossible, on envoie une erreur au fautif
//           send (client_fd, "ERROR_INVALID_MOVE\n", 19, 0);
//         }
//     }
//   else if (strcmp (command, "BID") == 0)
//     {
//       // ... logique similaire pour les enchères ...
//     }
// }

void
broadcast_move (game_t *game, char *type, int arg1, int arg2)
{
  char buffer[256];
  snprintf (buffer, sizeof (buffer), "%s %d %d\n", type, arg1, arg2);

  for (int i = 0; i < 4; i++)
    {
      // On envoie "UPDATE_PLAY 14 3" à chaque client connecté
      int client_fd = game->player_list[i].client_fd;
      if (client_fd >= 0)
        {
          send (client_fd, buffer, strlen (buffer), 0);
        }
    }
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
