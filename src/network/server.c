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
#include <unistd.h>

// F38
/**
 * @brief shutdown all client, size is defined by client_max
 */
void
shutdown_client (client_t* client, int size)
{
  for(int i=0;i<size;i++){
    if(client[i].ID != -1)
    {
      shutdown(client[i].FD, SHUT_RDWR);
      client[i].ID = -1;
      close(client[i].FD); 
    }  
  } 
} 

/**
 * @brief local set of instruction for create a new client
 */
void
new_client(client_t* client,struct sockaddr* addr,int fd, int size)
{
  for(int i=0;i<size;i++)
  {
    if(client[i].ID != -1)
    { 
      client[i].ID = i;
      client[i].addr = addr;
      client[i].FD = fd;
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
  printf("test");
  int tcp_s, udp_s, connec, ret,count_client = 0, yes = 1, bcast = 1;
  socklen_t len;
  fd_set read_fds;
  struct sockaddr_in server_addr, client_addr, broadcast_addr;
  struct timeval timeout;
  int client_max = 10;
  client_t client[client_max];
  //pour configurer les clients à "personne", représenter par -1
  for(int i = 0;i<client_max;i++)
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

  char *char_port = NULL;
  sprintf (char_port, "%d", port);

  int out_time = 0;
  while (out_time < 6)
    {
      FD_ZERO (&read_fds);
      FD_SET (tcp_s, &read_fds);

      timeout.tv_sec = 10;
      timeout.tv_usec = 0;

      int activity = select (tcp_s + 1, &read_fds, NULL, NULL, &timeout);

      if (activity == 0)
        {
          ret = sendto (udp_s, server_name, strlen (server_name) + 1, 0,
                        (struct sockaddr *)&client_addr, len);
          if (ret == -1)
          {
            return -1;
          }            
            ret = sendto (udp_s, " ", 1, 0,
                        (struct sockaddr *)&client_addr, len);
          if (ret == -1)
          {
            return -1;
          }

          ret = sendto (udp_s, char_port, strlen (char_port) + 1, 0,
                        (struct sockaddr *)&client_addr, len);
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
          if(count_client < 10)
          {
            len = sizeof (client_addr);
            memset (&client_addr, 0, len);
            connec = accept (tcp_s, (struct sockaddr *)&client_addr, &len);
            if (connec == -1) 
              return -1;

            new_client(client, (struct sockaddr *)&client_addr, connec, client_max);
            ret = sendto (tcp_s, "Hello", 5, 0, (struct sockaddr *)&client_addr,
                        len);
          } 
          
        }
      else if (activity > 0 && FD_ISSET (client[0].FD, &read_fds)) {
        char buffer[1024];
        int ret = recv(client[0].FD, buffer, 1024,0);
        if(ret <= 0)
        {
          close(client[0].FD);
          client[0].ID = -1;
        }
        else
        {
          buffer[ret] = '\0';
          if(strcmp(buffer, "CLIENT: PING"))
          {
            printf("%s \n",buffer);
            send(client[0].FD, "SERVEUR: PONG ", 14, 0);
            printf("SERVEUR: PONG ");
          }
          if(strcmp(buffer, "CLIENT: QUIT"))
          {
            buffer[ret] = '\0';
            printf("%s \n",buffer);
            send(client[0].FD, "SERVEUR: BYE", 12, 0);
            printf("SERVER: BYE \n");
          }
        }

      }
    }
  shutdown_client (client, client_max);
  printf ("timeout");
  net_server_stop (tcp_s, udp_s);

  return 0;
}

// F39
int
net_server_game_start (struct sockaddr_in client_ip[4])
{
  (void) client_ip;
  return 0;
}

int
net_players_list (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}
int
net_scoreboard (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}
int
net_server_status (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}

// F40
int
net_transmit_invitation (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}
int
net_send_player_history (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}
int
net_transmit_invit_answer (struct sockaddr_in client_ip)
{
  (void) client_ip;
  return 0;
}
int
net_set_status (int ID)
{
  (void) ID;
  return 0;
}
void
net_update_player_history (struct sockaddr_in client_ip, char *arg, int value,
                           bool incremente)
{
  (void) client_ip; (void) arg; (void) value;
  (void) incremente;
}
