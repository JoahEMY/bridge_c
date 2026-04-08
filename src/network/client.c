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
  struct timeval start, end;

  if (config->verbose)
    printf ("[INFO] Connecting to server at %s:%d...\n", host_ip, port);

  // Create TCP socket
  fd = socket (AF_INET, SOCK_STREAM, 0);
  if (fd == -1)
    {
      perror ("[ERROR] Could not create TCP socket");
      return -1;
    }

  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (port);
  server_addr.sin_addr.s_addr = inet_addr (host_ip);

  if (connect (fd, (struct sockaddr *)&server_addr, sizeof (server_addr))
      == -1)
    {
      if (config->verbose)
        fprintf (stderr, "[ERROR] Connection failed to %s:%d\n", host_ip,
                 port);
      close (fd);
      return -1;
    }

  if (config->verbose)
    printf ("[INFO] Successfully connected (FD: %d)\n", fd);

  // Store the FD in config for the UI to use
  config->server_fd = fd;

  /* * NOTE: This loop is mainly for CLI testing.
   * In the GUI version, this will be handled by GIOChannel.
   */
  fd_set read_fds;
  char buffer[1024];

  while (1)
    {
      FD_ZERO (&read_fds);
      FD_SET (fd, &read_fds);
      FD_SET (0, &read_fds); // STDIN

      if (select (fd + 1, &read_fds, NULL, NULL, NULL) < 0)
        break;

      // Server messages
      if (FD_ISSET (fd, &read_fds))
        {
          int n = recv (fd, buffer, sizeof (buffer) - 1, 0);
          if (n <= 0)
            {
              printf ("[INFO] Server disconnected.\n");
              break;
            }
          buffer[n] = '\0';

          if (config->debug)
            printf ("[DEBUG] Raw received: %s\n", buffer);

          if (strstr (buffer, "SERVER: PONG"))
            {
              gettimeofday (&end, NULL);
              long delta = (end.tv_sec - start.tv_sec) * 1000000
                           + (end.tv_usec - start.tv_usec);
              printf ("%s | Latency: %ld us\n", buffer, delta);
            }
          else
            {
              printf ("%s\n", buffer);
            }
        }

      // User input (CLI Mode)
      if (FD_ISSET (fd, &read_fds))
        {
          int n = recv (fd, buffer, sizeof (buffer) - 1, 0);
          if (n <= 0)
            break;
          buffer[n] = '\0';

          // ANALYSE DU MESSAGE (Le Dispatcher)
          if (strncmp (buffer, "HAND", 4) == 0)
            {
              hand_t hand
                  = parse_hand (buffer); // Une petite fonction utilitaire
              if (events->on_hand_received)
                events->on_hand_received (hand);
            }
          else if (strncmp (buffer, "UPDATE_BID", 10) == 0)
            {
              // extraire player et bid...
              if (events->on_bid_received)
                events->on_bid_received (p, b);
            }
          else if (events->on_message)
            {
              events->on_message (buffer);
            }
        }
    }

  config->server_fd = -1;
  close (fd);
  return 0;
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
