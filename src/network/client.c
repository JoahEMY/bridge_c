/**
 * @file client.h
 * @brief function relative to client in a hosting game
 */

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// F38
int
net_join_server (char *host_ip, uint16_t port)
{
  int s, ret;
  struct sockaddr_in server_addr;

  // create a tcp socket
  s = socket (AF_INET, SOCK_STREAM, 0);
  if (s == -1)
    return -1;

  // fill a structure with the server's address
  memset (&server_addr, 0, sizeof (server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons (port);
  server_addr.sin_addr.s_addr = inet_addr (host_ip);

  //connect to the server
  ret = connect(s, (struct sockaddr *)&server_addr, sizeof(server_addr));
  if(ret == -1)
    return -1;

  


}
int
net_server_list ()
{
  return 0;
}
int
net_quit (void)
{
  return 0;
}
int
net_ping (void)
{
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
net_ask_new_game_with (int ID[3])
{
  return 0;
}

// F40
int
net_game_invite (int ID)
{
  return 0;
}
int
net_ask_player_history (int ID)
{
  return 0;
}
int
net_accept (int ID)
{
  return 0;
}
int
net_decline (int ID)
{
  return 0;
}
int
net_cancel (int ID)
{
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