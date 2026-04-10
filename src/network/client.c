/**
 * @file client.c
 * @brief Client-side networking functions for the bridge game.
 */

#include "network/client.h"
#include "ai/ai.h"
#include "network/network_event.h"
#include "utils/utils.h"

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
    printf ("[INFO-CLIENT] Connecting to server at %s:%d...\n", host_ip, port);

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

/**
 * @brief Processes a single message received from the server.
 * This function helps keep net_process_incoming clean.
 */
static void
handle_single_message (char *line, game_t *game, net_events_t *events,
                       config_info_t *config)
{
  char cmd[32];
  if (sscanf (line, "%31s", cmd) < 1)
    return;

  if (config->settings.debug)
    {
      printf ("[DEBUG-CLI] Processing: %s\n", line);
    }
  if (strcmp (cmd, "WELCOME") == 0)
    {
      int me;
      sscanf (line, "WELCOME %d", &me);
      game->me_absolute = (direction_t)me;
      game->phase = PHASE_FINISHED;
      printf ("Je suis le joueur : %s\n",
              direction_to_string (game->me_absolute));
    }
  else if (strcmp (cmd, "GAME_START") == 0)
    {
      game->phase = PHASE_BIDDING;
      if (events->on_message)
        events->on_message ("Le jeu commence !");
    }
  else if (strcmp (cmd, "UPDATE_PLAY") == 0)
    {
      int player_idx, val, color;
      sscanf (line, "%*s %d %d %d", &player_idx, &val, &color);
      if (config->settings.debug)
        {
          printf ("[DEBUG] Sending '%s' to server\n", line);
        }

      card_t played_card = card_create (color, val);

      if (events->on_card_played)
        events->on_card_played ((direction_t)player_idx, played_card, game);
    }
  else if (strncmp (cmd, "UPDATE_BID", 10) == 0)
    {
      int p_idx, lvl = 0, str = 0;
      bid_type_t type = (strstr (cmd, "_PASS"))       ? BID_PASS
                        : (strstr (cmd, "_DOUBLE"))   ? BID_DOUBLE
                        : (strstr (cmd, "_REDOUBLE")) ? BID_REDOUBLE
                                                      : BID_CALL;

      sscanf (line, "%*s %d %d %d", &p_idx, &lvl, &str);
      bid_t new_bid = { (direction_t)p_idx, type, lvl, (color_t)str };
      if (events->on_bid_received)
        events->on_bid_received ((direction_t)p_idx, new_bid, game);
    }
  else if (strcmp (cmd, "FINAL_CONTRACT") == 0)
    {
      int decl, lvl, trump;
      sscanf (line, "FINAL_CONTRACT %d %d %d", &decl, &lvl, &trump);
      if (events->on_message)
        {
          char buf[64];
          snprintf (buf, sizeof (buf), "Contract : %d %s  by %s. %s start",
                    lvl, color_to_string (trump),
                    relative_direction_to_string (
                        get_relative_position (decl, game->me_absolute)),
                    relative_direction_to_string (get_relative_position (
                        game->current_player, game->me_absolute)));
          events->on_message (buf);
        }
    }
  else if (strcmp (cmd, "UPDATE_DUMMY") == 0)
    {
      int dummy_idx;
      sscanf (line, "UPDATE_DUMMY %d", &dummy_idx);
      game->dummy = (direction_t)dummy_idx;

      char *ptr = line;
      for (int i = 0; i < 2; i++)
        ptr = strchr (ptr, ' ') + 1;

      if (config->settings.debug)
        {
          printf ("[DEBUG] sent dummy hand at absolure pos %s (relative %s)\n",
                  direction_to_string (game->dummy),
                  direction_to_string (
                      get_relative_position (game->dummy, game->me_absolute)));
        }
      int v, c, n;
      while (sscanf (ptr, "%d %d%n", &v, &c, &n) == 2)
        {
          hand_add_card (&game->player_list[dummy_idx].hand,
                         card_create (c, v));
          ptr += n;
        }
    }
  else if (strcmp (cmd, "HAND_DATA") == 0)
    {
      hand_t h;
      hand_init (&h);
      int v, c, n;
      char *ptr = line + 9;
      while (sscanf (ptr, "%d %d%n", &v, &c, &n) == 2)
        {
          hand_add_card (&h, card_create (c, v));
          ptr += n;
        }
      game->player_list[game->me_absolute].hand = h;
      if (events->on_hand_received)
        events->on_hand_received (h, game);
    }
  else if (strcmp (cmd, "SERVEUR:") == 0)
    {
      if (strstr (line, "PONG") != NULL)
        {
          long time_ping;
          struct timeval end;
          char buffer[128];

          gettimeofday (&end, NULL);

          time_ping = (end.tv_sec - game->last_ping_time.tv_sec) * 1000000L
                      + (end.tv_usec - game->last_ping_time.tv_usec);

          snprintf (buffer, sizeof (buffer), "[PING] Latence : %ld us",
                    time_ping);

          if (events->on_message)
            events->on_message (buffer);
        }
    }
}

int
net_process_incoming (int fd, game_t *game, net_events_t *events,
                      config_info_t *config)
{
  char buffer[2048];
  int n = recv (fd, buffer, sizeof (buffer) - 1, 0);
  if (n <= 0)
    return -1;
  buffer[n] = '\0';

  // strtok utilise un pointeur interne statique
  char *line = strtok (buffer, "\n");
  while (line != NULL)
    {
      handle_single_message (line, game, events, config);
      line = strtok (NULL, "\n");
    }
  network_trigger_ai (game, fd, config);
  return 1;
}

int
net_list_local_servers (config_info_t *config)
{
  int udp_fd;
  struct sockaddr_in udp_addr;
  char buffer[1024];

  if (config->verbose)
    printf ("[INFO-CLIENT] Listening for local server broadcasts on port "
            "12346...\n");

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

void
network_trigger_ai (game_t *game, int socket_fd, config_info_t *config)
{
  /* Basic safety checks */
  if (!game || game->phase == PHASE_FINISHED)
    return;

  /* Only proceed if this client was launched in AI mode (-a) */
  if (!config->local_ai_mode)
    return;

  /* 1. Authority Check: Is it our turn to think? */
  bool is_my_turn = false;
  direction_t current = game->current_player;

  /* Case A: It is our actual seat's turn */
  if (current == game->me_absolute)
    {
      is_my_turn = true;
    }
  /* Case B: We are the declarer and it's the dummy's turn to play */
  else if (game->phase == PHASE_PLAY && current == game->dummy
           && game->declarer == game->me_absolute)
    {
      if (config->verbose)
        printf ("[DEBUG] Local AI acting as declarer for dummy player\n");
      is_my_turn = true;
    }

  if (!is_my_turn)
    return;

  if (config->verbose)
    printf ("[INFO] AI is thinking for player %s...\n",
            direction_to_string (current));

  /* 3. Action Selection & Network Transmission */
  if (game->phase == PHASE_BIDDING)
    {
      /* Ensure the AI core knows it's authorized to process this hand */
      game->player_list[current].is_ai = true;

      bid_t bid = ai_select_bid (game);

      if (config->verbose)
        printf ("[DEBUG] Local AI selected bid: %s\n", bid_to_string (bid));

      net_send_bid (socket_fd, bid, config);
    }
  else if (game->phase == PHASE_PLAY)
    {
      /* Ensure the AI core knows it's authorized to process this hand */
      game->player_list[current].is_ai = true;

      card_t card = ai_select_card (game);

      if (config->verbose)
        printf ("[DEBUG] Local AI selected card: %d of %s\n", card.value,
                color_to_string (card.color));

      net_play_card (socket_fd, card, config);
    }
}

int
handle_network_action (char *arg, game_t *game, config_info_t *config)
{
  int lvl;
  color_t suit;
  card_t card;

  if (!strcmp (arg, "exit"))
    {
      return net_quit (game->player_list[game->me_absolute].client_fd, config);
    }
  else if (!strcmp (arg, "ping"))
    {
      return net_ping (game->player_list[game->me_absolute].client_fd, game,
                       config);
    }

  if (game->phase == PHASE_BIDDING)
    {

      if (!strcmp (arg, "P") || !strcmp (arg, "PASS"))
        return net_send_bid (config->server_fd,
                             (bid_t){ 0, BID_PASS, 0, UNKNOWN_SUIT }, config);

      if (!strcmp (arg, "X") || !strcmp (arg, "DOUBLE"))
        return net_send_bid (config->server_fd,
                             (bid_t){ 0, BID_DOUBLE, 0, UNKNOWN_SUIT },
                             config);

      if (!strcmp (arg, "XX") || !strcmp (arg, "REDOUBLE"))
        return net_send_bid (config->server_fd,
                             (bid_t){ 0, BID_REDOUBLE, 0, UNKNOWN_SUIT },
                             config);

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
net_ping (int socket, game_t *game, config_info_t *config)
{
  if (config->settings.debug)
    printf ("[DEBUG] Sending PING to server (FD: %d)\n", socket);

  // ON ENREGISTRE L'HEURE ICI
  gettimeofday (&game->last_ping_time, NULL);

  if (send (socket, "CLIENT: PING\n", 13, 0) == -1) // Ajout du \n par sécurité
    return -1;
  return 0;
}

int
net_quit (int socket, config_info_t *config)
{
  if (config->verbose)
    printf ("[INFO-CLIENT] Sending QUIT to server...\n");

  send (socket, "CLIENT: QUIT\n", 12, 0);

  // Graceful wait for "BYE" or timeout
  struct timeval tv = { 2, 0 };
  setsockopt (socket, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv);

  char buffer[64];
  int n = recv (socket, buffer, sizeof (buffer) - 1, 0);
  if (n > 0)
    {
      buffer[n] = '\0';
      if (config->settings.debug)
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
    printf ("[INFO-CLIENT] Requesting new game: %s\n", msg);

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
    printf ("[INFO-CLIENT] Playing card: %d of %s\n", card.value,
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
    printf ("[INFO-CLIENT] Sending bid: %s", buffer);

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
