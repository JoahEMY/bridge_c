/**
 * @file client.h
 * @brief function relative to client in a hosting game
 */

#include "network/client.h"

#include <arpa/inet.h>
#include <bits/time.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

// F38
int net_quit (int socket);
int net_ping (int socket);

// F39
int net_ask_server_status ();
int net_ask_new_game_with (int ID[3], int socket);

void
emptyBuffer ()
{
  int c = 0;
  while (c != '\n' && c != EOF)
    {
      c = getchar ();
    }
}

int
net_join_server (char *host_ip, uint16_t port)
{
  int fd, ret;
  struct sockaddr_in server_addr;
  long time_ping;
  struct timeval start, end;

  // create a tcp socket
  fd = socket (AF_INET, SOCK_STREAM, 0);
  if (fd == -1)
    return -1;

  // fill a structure with the server's address
  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (port);
  server_addr.sin_addr.s_addr = inet_addr (host_ip);

  // connect to the server
  ret = connect (fd, (struct sockaddr *)&server_addr, sizeof (server_addr));
  if (ret == -1)
    return -1;

  fd_set read_fds;
  char buffer[1024];

  while (1)
    {
      FD_ZERO (&read_fds);
      FD_SET (fd, &read_fds); // TCP Socket
      FD_SET (0, &read_fds);  // STDIN

      select (fd + 1, &read_fds, NULL, NULL, NULL);

      // listen server
      if (FD_ISSET (fd, &read_fds))
        {
          int n = recv (fd, buffer, sizeof (buffer) - 1, 0);
          if (n <= 0)
            {
              printf ("\nServeur déconnecté.\n");
              break;
            }
          buffer[n] = '\0';
          if (strcmp ("SERVEUR: PONG", buffer))
            {
              gettimeofday (&end, NULL);
              time_ping = (end.tv_sec - start.tv_sec) * 1000000
                          + (end.tv_usec - start.tv_usec);
              printf ("%s TIME=%ld us \n", buffer, time_ping);
            }
          else
            {
              printf ("%s \n", buffer);
            }
        }

      // User message
      if (FD_ISSET (0, &read_fds))
        {
          fgets (buffer, sizeof (buffer), stdin);
          buffer[strcspn (buffer, "\n")] = '\0';
          if (strcmp (buffer, "quit") == 0)
            {
              printf ("CLIENT: QUIT\n");
              net_quit (fd);
              break;
            }
          else if (strcmp (buffer, "ping") == 0)
            {
              net_ping (fd);
              gettimeofday (&start, 0);
            }
          else if (strcmp (buffer, "server_status") == 0)
            {
            }
          else if (strncmp (buffer, "new", 3) == 0)
            {
              int asked_id[4];

              int find = sscanf (buffer, "%*s %d %d %d %d", &asked_id[0],
                                 &asked_id[1], &asked_id[2], &asked_id[3]);

              int err = 0;
              if (find != 4)
                {
                  printf ("new: there lack some argument, write 4 ID and -1 "
                          "in empty space if needed \n");
                  err = -1;
                }

              for (int i = 0; i < 4; i++)
                {
                  if (asked_id[i] > 9 || asked_id[i] < -1)
                    {
                      printf ("new: one or some ID is invalid \n");
                      err = -1;
                    }
                }
              if (err == 0)
                {
                  net_ask_new_game_with (asked_id, fd);
                }
            }
          else
            {
              printf ("command not implemented or not possible\n");
            }
        }
    }
  return 0;
}
int
net_server_list (void)
{
  int udp_fd, ret;
  struct sockaddr_in udp_addr;
  char buffer[1024];

  // socket
  udp_fd = socket (AF_INET, SOCK_DGRAM, 0);

  // reuse the port in case of multi client
  int reuse = 1;
  setsockopt (udp_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof (reuse));

  udp_addr.sin_family = AF_INET;
  udp_addr.sin_port = htons (12346);
  udp_addr.sin_addr.s_addr = INADDR_ANY; // Écoute sur toutes les interfaces

  ret = bind (udp_fd, (struct sockaddr *)&udp_addr, sizeof (udp_addr));
  if (ret == -1)
    {
      return -1;
    }
  fd_set read_fds;

  printf ("server which broadcast will be display with other broadcast "
          "message, tap q followed by enter to leave \n");
  while (1)
    {
      FD_ZERO (&read_fds);
      FD_SET (udp_fd, &read_fds); // socket UDP read
      FD_SET (0, &read_fds);      // STDIN read

      select (udp_fd + 1, &read_fds, NULL, NULL, NULL);
      if (FD_ISSET (udp_fd, &read_fds))
        {
          int n
              = recvfrom (udp_fd, buffer, sizeof (buffer) - 1, 0, NULL, NULL);
          if (n > 0)
            {
              buffer[n] = '\0';
              // On affiche le broadcast avec un tag spécial
              printf ("\n Server: %s\n> ", buffer);
              fflush (stdout);
            }
        }

      if (FD_ISSET (0, &read_fds))
        {
          fgets (buffer, sizeof (buffer), stdin);
          buffer[strcspn (buffer, "\n")] = '\0';
          if (strcmp (buffer, "q") == 0)
            {
              printf ("QUIT\n");
              break;
            }
        }
    }
  return 0;
}
int
net_quit (int socket)
{
  if (send (socket, "CLIENT: QUIT", 12, 0) == -1)
    {
      return -1;
    }
  fd_set read_fds;
  struct timeval timeout;

  char buffer[1024];

  while (1)
    {
      FD_ZERO (&read_fds);
      FD_SET (socket, &read_fds);

      timeout.tv_sec = 3;
      timeout.tv_usec = 0;

      int activity = select (socket + 1, &read_fds, NULL, NULL, &timeout);
      if (activity == 0)
        {
          close (socket);
          return 0;
        }
      else if (activity > 0 && FD_ISSET (socket, &read_fds))
        {
          int n = recv (socket, buffer, sizeof (buffer) - 1, 0);
          if (n <= 0)
            {
              printf ("\nServeur déconnecté.\n");
              return 0;
            }
          buffer[n] = '\0';
          printf ("%s \n", buffer);
          close (socket);
          return 0;
        }
    }
}
int
net_ping (int socket)
{
  printf ("ClIENT: PING\n");
  if (write (socket, "CLIENT: PING", 12) == -1)
    {
      return -1;
    }
  return 0;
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
int
net_ask_new_game_with (int ID[3], int socket)
{
  char char_id[4][2];
  for (int i = 0; i < 4; i++)
    {
      if (ID[i] > 10 || ID[i] < -1)
        {
          return -1;
        }
      sprintf (char_id[i], "%d", ID[i]);
    }
  char buffer[64];
  strcpy (buffer, "new ");
  for (int i = 0; i < 4; i++)
    {
      strcat (buffer, char_id[i]);
      strcat (buffer, " ");
    }

  send (socket, buffer, strlen (buffer), 0);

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
