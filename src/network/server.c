/**
 * @file server.c
 * @brief function relative to hosting a game
 */

#include "network/server.h"

#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "ui/utils/utils.h"

int net_server_status (client_t *client, int FD, char port[6], int size,
                       int nb_game);

void
shutdown_client (client_t *client, int size)
{
  for (int i = 0; i < size; i++)
    {
      if (client[i].ID != -1)
        {
          shutdown (client[i].FD, SHUT_RDWR);
          client[i].ID = -1;
          close (client[i].FD);
        }
    }
}

/**
 * @brief local set of instruction for create a new client
 */
void
new_client (client_t *client, struct sockaddr_in *addr, int fd, int size)
{
  for (int i = 0; i < size; i++)
    {
      if (client[i].ID == -1)
        {
          client[i].ID = i;
          client[i].addr = *addr;
          client[i].FD = fd;
          client[i].status = 0;
          break;
        }
    }
}

void
net_server_stop (int socket_tcp, int socket_udp)
{
  close (socket_tcp);
  close (socket_udp);
}

int
net_server_start (uint16_t port, char *server_name)
{
  int tcp_s, udp_s, connec, ret, count_client = 0, yes = 1, bcast = 1;
  socklen_t len;
  fd_set read_fds;
  struct sockaddr_in server_addr, client_addr, broadcast_addr;
  struct timeval timeout;
  int client_max = 10;
  client_t client[client_max];
  char buffer[1024];
  int nb_game = 0;
  // for config client to ID -1 mean nobody
  for (int i = 0; i < client_max; i++)
    {
      client[i].ID = -1;
    }

  // create a tcp socket
  tcp_s = socket (AF_INET, SOCK_STREAM, 0);
  if (tcp_s == -1)
    return -1;

  // bind it to my server address
  ret = setsockopt (tcp_s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof (yes));
  if (ret == -1)
    return -1;
  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (port);
  server_addr.sin_addr.s_addr = INADDR_ANY;
  ret = bind (tcp_s, (struct sockaddr *)&server_addr, sizeof (server_addr));
  if (ret == -1)
    {
      printf ("bind error, port maybe already use");
      return -1;
    }

  // create a udp socket
  udp_s = socket (AF_INET, SOCK_DGRAM, 0);
  if (udp_s == -1)
    return -1;

  // configure the broadcast
  ret = setsockopt (udp_s, SOL_SOCKET, SO_BROADCAST, &bcast, sizeof (bcast));
  if (ret == -1)
    return -1;
  memset (&broadcast_addr, 0, sizeof (broadcast_addr));
  broadcast_addr.sin_family = AF_INET;
  broadcast_addr.sin_port = htons (12346);
  broadcast_addr.sin_addr.s_addr = inet_addr ("255.255.255.255");

  // make the server wait for client, one by one
  ret = listen (tcp_s, 1);
  if (ret == -1)
    return -1;

  char char_port[6];
  sprintf (char_port, "%d", port);

  int out_time = 0;
  while (out_time < 6)
    {
      FD_ZERO (&read_fds);
      FD_SET (tcp_s, &read_fds);
      int max_fd = tcp_s;
      for (int i = 0; i < client_max; i++)
        {
          if (client[i].ID != -1)
            {
              FD_SET (client[i].FD, &read_fds);
              if (client[i].FD > max_fd)
                {
                  max_fd = client[i].FD;
                }
            }
        }

      timeout.tv_sec = 10;
      timeout.tv_usec = 0;

      int activity = select (max_fd + 1, &read_fds, NULL, NULL, &timeout);

      if (activity == 0)
        {
          len = sizeof (broadcast_addr);
          strcat (strcpy (buffer, server_name), " ");
          strcat (buffer, char_port);
          ret = sendto (udp_s, buffer, strlen (buffer) + 1, 0,
                        (struct sockaddr *)&broadcast_addr, len);
          if (ret == -1)
            {
              return -1;
            }

          out_time += 1;
        }
      else if (activity > 0 && FD_ISSET (tcp_s, &read_fds))
        {
          out_time = 0;
          count_client++;
          if (count_client < 10)
            {
              len = sizeof (client_addr);
              memset (&client_addr, 0, len);
              connec = accept (tcp_s, (struct sockaddr *)&client_addr, &len);
              if (connec == -1)
                return -1;

              new_client (client, &client_addr, connec, client_max);
            }
        }
      else if (activity > 0)
        {
          for (int i = 0; i < client_max; i++)
            {
              if (client[i].ID != -1 && FD_ISSET (client[i].FD, &read_fds))
                {
                  out_time = 0;
                  int ret = recv (client[i].FD, buffer, 1024, 0);
                  if (ret <= 0)
                    {
                      close (client[i].FD);
                      client[i].ID = -1;
                    }
                  else
                    {
                      buffer[ret] = '\0';
                      if (strcmp (buffer, "CLIENT: PING") == 0)
                        {
                          printf ("%s \n", buffer);
                          send (client[i].FD, "SERVEUR: PONG ", 14, 0);
                          printf ("SERVEUR: PONG \n");
                        }
                      if (strcmp (buffer, "CLIENT: QUIT") == 0)
                        {
                          buffer[ret] = '\0';
                          printf ("%s \n", buffer);
                          send (client[i].FD, "SERVEUR: BYE", 12, 0);
                          printf ("SERVER: BYE \n");
                        }
                      if (strcmp (buffer, "CLIENT: SSTATUS") == 0)
                        {
                          buffer[ret] = '\0';
                          printf ("%s \n", buffer);
                          net_server_status (client, client[i].FD, char_port,
                                             client_max, nb_game);
                          printf ("SERVER: SERVER STATUS SEND \n");
                        }

                      if (strncmp (buffer, "new", strlen ("new")) == 0)
                        {

                          int asked_id[4];

                          int find = sscanf (buffer, "%*s %d %d %d %d",
                                             &asked_id[0], &asked_id[1],
                                             &asked_id[2], &asked_id[3]);

                          int err = 0;
                          if (find == 0 || find == EOF)
                            {
                              send (client[i].FD,
                                    "SERVEUR: CANNOT NEW: NO ID FOUND\n",
                                    strlen (
                                        "SERVEUR: CANNOT NEW: NO ID FOUND\n"),
                                    0);
                              err = -1;
                            }
                          else
                            {
                              for (int j = 0; j < find; j++)
                                {
                                  if (asked_id[j] < -1
                                      || asked_id[i] > client_max)
                                    {
                                      send (
                                          client[i].FD,
                                          "SERVEUR: CANNOT NEW: INVALID ID\n",
                                          strlen ("SERVEUR: CANNOT NEW: "
                                                  "INVALID ID\n"),
                                          0);
                                      err = -1;
                                    }
                                }
                            }
                          if (err == 0)
                            {
                              /* int tempID[4];
                               for (int j = 0; j<find; j++) {
                                   tempID[j] = asked_id[j];
                               }*/
                              // launch_cli(&config, tempID);
                            }
                        }
                    }
                }
            }
        }
    }
  shutdown_client (client, client_max);
  printf ("timeout \n");
  net_server_stop (tcp_s, udp_s);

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
