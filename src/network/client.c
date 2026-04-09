/**
 * @file client.c
 * @brief Client-side networking functions for the bridge game.
 */

#include "network/client.h"
#include "network/network_event.h"
#include "ui/utils/utils.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

/* --- Utility --- */

void
clear_stdin_buffer ()
{
  int c;
  while ((c = getchar ()) != '\n' && c != EOF)
    ;
}

/* --- Core Networking --- */

int
net_join_server (char *host_ip, uint16_t port, net_events_t *events,
                 config_info_t *config)
{
  int fd;
  struct sockaddr_in server_addr;

  if (config->verbose)
    printf ("[INFO] Connecting to server at %s:%d...\n", host_ip, port);

  fd = socket (AF_INET, SOCK_STREAM, 0);
  if (fd == -1)
    return -1;

  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (port);
  server_addr.sin_addr.s_addr = inet_addr (host_ip);

  if (connect (fd, (struct sockaddr *)&server_addr, sizeof (server_addr))
      == -1)
    {
      close (fd);
      return -1;
    }

  config->server_fd = fd;
  events->on_connected (fd);

  return 0;
}

int
net_process_incoming (int fd, game_t *game, net_events_t *events,
                      config_info_t *config)
{
  char buffer[1024];
  int valrecv = recv (fd, buffer, sizeof (buffer) - 1, 0);
  if (valrecv <= 0)
    return -1;
  buffer[valrecv] = '\0';
  direction_t me_absolute;
  if (valrecv <= 0)
    {
      if (config && config->verbose)
        printf ("[INFO] Server disconnected or error.\n");
      return -1; // Trigger a disconnect sequence in your main loop
    }

  if (config && config->debug)
    printf ("[DEBUG-CLI] Received from server: %s", buffer);

  // Buffer can contain multiple messages separated by \n.
  // Let's parse the first one for simplicity here:
  char cmd[32];
  if (sscanf (buffer, "%31s", cmd) >= 1)
    {
      if (strncmp (buffer, "WELCOME", 7) == 0)
        {
          sscanf (buffer, "WELCOME %d", &me_absolute);
          printf ("Je suis le joueur absolu : %s\n",
                  direction_to_string (me_absolute));
          game->me_absolute = me_absolute;
        }
      if (strcmp (cmd, "GAME_START") == 0)
        {
          char msg[128];
          snprintf (msg, sizeof (msg), "Game started! %s is the first player.",
                    direction_to_string (get_relative_position (
                        game->current_player, game->me_absolute)));
          if (events->on_message)
            events->on_message (msg);
        }
      else if (strcmp (cmd, "UPDATE_PLAY") == 0)
        {
          int player_idx, val, color;
          sscanf (buffer, "%*s %d %d %d", &player_idx, &val, &color);
          if (config->debug)
            {
              printf ("[DEBUG] Sending '%s' to server\n", buffer);
            }

          card_t played_card = card_create (color, val);

          if (events->on_card_played)
            events->on_card_played ((direction_t)player_idx, played_card,
                                    game);
        }
      else if (strncmp (cmd, "UPDATE_BID", 10) == 0)
        {
          int player_idx, lvl = 0, strain = 0;
          bid_type_t type = BID_CALL; // Par défaut

          // 1. On détermine le type en regardant le nom de la commande
          if (strstr (cmd, "_PASS"))
            type = BID_PASS;
          else if (strstr (cmd, "_DOUBLE"))
            type = BID_DOUBLE;
          else if (strstr (cmd, "_REDOUBLE"))
            type = BID_REDOUBLE;
          else
            type = BID_CALL;

          // 2. On extrait les données numériques
          // Le %*s saute "UPDATE_BID_XXX"
          sscanf (buffer, "%*s %d %d %d", &player_idx, &lvl, &strain);

          if (config->debug)
            {
              printf ("[DEBUG] Bid received: Player %d, Type %d, Lvl %d\n",
                      player_idx, type, lvl);
            }

          // 3. On utilise le TYPE détecté au lieu de BID_CALL
          bid_t new_bid
              = { (direction_t)player_idx, type, lvl, (color_t)strain };

          if (events->on_bid_received)
            events->on_bid_received ((direction_t)player_idx, new_bid, game);
        }
      else if (strncmp (buffer, "HAND_DATA", 9) == 0)
        {
          hand_t new_hand;
          hand_init (&new_hand);

          // On parse les paires "valeur couleur"
          char *ptr = buffer + 10; // On saute "HAND_DATA "
          int val, col;
          // On utilise sscanf dans une boucle pour lire les 13 cartes
          int offset = 0;
          int read_count = 0;
          while (sscanf (ptr + offset, "%d %d%n", &val, &col, &valrecv) == 2)
            {
              hand_add_card (&new_hand, card_create (col, val));
              offset += valrecv;
              read_count++;
            }

          if (config->debug)
            printf ("[DEBUG-CLI] %d cards parsed.\n", read_count);

          // ON MET À JOUR LE JEU LOCAL
          // Note : Il faudra que le serveur dise au client quelle est sa
          // position (N, S, E, O) Pour l'instant on suppose que le client
          // est NORTH par défaut pour tester
          game->player_list[NORTH].hand = new_hand;

          if (events->on_hand_received)
            {
              events->on_hand_received (new_hand, game);
            }
        }
    }
  return 1;
}

int
net_list_local_servers (config_info_t *config)
{
  int udp_fd;
  struct sockaddr_in udp_addr;
  char buffer[1024];

  if (config->verbose)
    printf ("[INFO] Listening for local server broadcasts on port 12346...\n");

  udp_fd = socket (AF_INET, SOCK_DGRAM, 0);
  int reuse = 1;
  setsockopt (udp_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof (reuse));

  memset (&udp_addr, 0, sizeof (udp_addr));
  udp_addr.sin_family = AF_INET;
  udp_addr.sin_port = htons (12346);
  udp_addr.sin_addr.s_addr = INADDR_ANY;

  if (bind (udp_fd, (struct sockaddr *)&udp_addr, sizeof (udp_addr)) == -1)
    {
      perror ("[ERROR] UDP Bind failed");
      return -1;
    }

  printf ("Searching for servers (press 'q' then Enter to stop)...\n");

  while (1)
    {
      fd_set read_fds;
      FD_ZERO (&read_fds);
      FD_SET (udp_fd, &read_fds);
      FD_SET (0, &read_fds);

      select (udp_fd + 1, &read_fds, NULL, NULL, NULL);

      if (FD_ISSET (udp_fd, &read_fds))
        {
          int n
              = recvfrom (udp_fd, buffer, sizeof (buffer) - 1, 0, NULL, NULL);
          if (n > 0)
            {
              buffer[n] = '\0';
              printf (" [DISCOVERY] Server found: %s\n", buffer);
            }
        }

      if (FD_ISSET (0, &read_fds))
        {
          fgets (buffer, sizeof (buffer), stdin);
          if (buffer[0] == 'q')
            break;
        }
    }

  close (udp_fd);
  return 0;
}

/* --- API Functions --- */

int
handle_network_action (char *arg, game_t *game, config_info_t *config)
{
  int lvl;
  color_t suit;
  card_t card;

  if (game->phase == PHASE_BIDDING)
    {

      if (!strcmp (arg, "P") || !strcmp (arg, "PASS"))
        return net_send_bid (config->server_fd,
                             (bid_t){ 0, BID_PASS, 0, UNKNOWN_SUIT }, config);

      if (parse_bid (arg, &lvl, &suit, config))
        return net_send_bid (config->server_fd,
                             (bid_t){ 0, BID_CALL, lvl, suit }, config);
    }
  else if (game->phase == PHASE_PLAY)
    {
      if (parse_card (arg, &card, config))
        return net_play_card (config->server_fd, card, config);
    }

  return -1; // Commande inconnue
}

int
net_ping (int socket, config_info_t *config)
{
  if (config->debug)
    printf ("[DEBUG] Sending PING to server (FD: %d)\n", socket);

  if (send (socket, "CLIENT: PING", 12, 0) == -1)
    return -1;
  return 0;
}

int
net_quit (int socket, config_info_t *config)
{
  if (config->verbose)
    printf ("[INFO] Sending QUIT to server...\n");

  send (socket, "CLIENT: QUIT", 12, 0);

  // Graceful wait for "BYE" or timeout
  struct timeval tv = { 2, 0 };
  setsockopt (socket, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

  char buffer[64];
  int n = recv (socket, buffer, sizeof (buffer) - 1, 0);
  if (n > 0)
    {
      buffer[n] = '\0';
      if (config->debug)
        printf ("[DEBUG] Server said: %s\n", buffer);
    }

  close (socket);
  return 0;
}

int
net_ask_new_game_with (int IDs[4], int socket, config_info_t *config)
{
  char msg[64];
  sprintf (msg, "new %d %d %d %d", IDs[0], IDs[1], IDs[2], IDs[3]);

  if (config->verbose)
    printf ("[INFO] Requesting new game: %s\n", msg);

  if (send (socket, msg, strlen (msg), 0) == -1)
    return -1;
  return 0;
}

int
net_play_card (int socket_fd, card_t card, config_info_t *config)
{
  char buffer[128];
  snprintf (buffer, sizeof (buffer), "PLAY %d %d\n", card.value, card.color);

  if (config->verbose)
    printf ("[INFO] Playing card: %d of %s\n", card.value,
            color_to_string (card.color));

  if (send (socket_fd, buffer, strlen (buffer), 0) < 0)
    {
      perror ("[ERROR] net_play_card failed");
      return 0;
    }
  return 1;
}

int
net_send_bid (int socket_fd, bid_t bid, config_info_t *config)
{
  char buffer[128];

  if (bid.type == BID_CALL)
    snprintf (buffer, sizeof (buffer), "BID_CALL %d %d\n", bid.level,
              bid.strain);

  else if (bid.type == BID_PASS)
    snprintf (buffer, sizeof (buffer), "BID_PASS\n");

  else if (bid.type == BID_DOUBLE)
    snprintf (buffer, sizeof (buffer), "BID_DOUBLE\n");

  else if (bid.type == BID_REDOUBLE)
    snprintf (buffer, sizeof (buffer), "BID_REDOUBLE\n");

  if (config->verbose)
    printf ("[INFO] Sending bid: %s", buffer);

  if (send (socket_fd, buffer, strlen (buffer), 0) < 0)
    {
      perror ("[ERROR] net_send_bid failed");
      return 0;
    }
  return 1;
}

// F39
int
net_ask_player_list ()
{
  return 0;
}

int
net_ask_scoreboard ()
{
  return 0;
}

int
net_ask_server_status ()
{
  return 0;
}

// F40
int
net_game_invite (int ID)
{
  (void)ID;
  return 0;
}

int
net_ask_player_history (int ID)
{
  (void)ID;
  return 0;
}

int
net_accept (int ID)
{
  (void)ID;
  return 0;
}

int
net_decline (int ID)
{
  (void)ID;
  return 0;
}

int
net_cancel (int ID)
{
  (void)ID;
  return 0;
}

int
net_away (void)
{
  return 0;
}

int
net_back (void)
{
  return 0;
}
