/**
 * @file client.h
 * @brief function relative to client in a hosting game
 */

#include "network/client.h"
#include <arpa/inet.h>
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

// F38
int net_quit(int socket);
int net_ping(int socket);

	
void emptyBuffer()
{
    int c = 0;
    while (c != '\n' && c != EOF)
    {
        c = getchar();
    }
}

int
net_join_server (char *host_ip, uint16_t port)
{
  int s, ret;
  struct sockaddr_in server_addr;
  time_t time1, time2;
  unsigned long time_ping;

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

fd_set read_fds;
char buffer[1024];

while (1) {
    FD_ZERO(&read_fds);
    FD_SET(s, &read_fds);      // On surveille le socket
    FD_SET(0, &read_fds);       // On surveille le clavier (stdin)

    // select bloque jusqu'à ce qu'un des deux soit prêt
    select(s + 1, &read_fds, NULL, NULL, NULL);

    // CAS 1 : Le serveur a envoyé quelque chose
    if (FD_ISSET(s, &read_fds)) {
        int n = recv(s, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0) {
            printf("Serveur déconnecté.\n");
            break;
        }
        if(strcmp("SERVEUR: PONG", buffer))
        {
          time2 = time(NULL);
          time_ping = (unsigned long) (difftime(time2, time1)*1000);
          buffer[n] = '\0';
          printf("%s TIME=%ld ms", buffer,time_ping);
          emptyBuffer();
        }
        else
        {
          buffer[n] = '\0';
          printf("%s \n", buffer);
          emptyBuffer();
        }
        
    }

    // CAS 2 : L'utilisateur a tapé un message
    if (FD_ISSET(0, &read_fds)) {
        fgets(buffer, sizeof(buffer), stdin);
        if(strcmp(buffer, "quit")==0) 
        {
          net_quit(s);
        }
        else if (strcmp(buffer, "ping")==0) 
        {
          net_ping(s);
          time1 = time(NULL);
        }
        printf("> ");
        emptyBuffer();
    }
  }
  return 0;
}
int
net_server_list (void)
{
    int udp_fd,ret;
    struct sockaddr_in udp_addr;
    char buffer[1024];

    // Création socket UDP
    udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
    
    // Autoriser la réutilisation du port (utile si plusieurs clients sur la même machine)
    int reuse = 1;
    setsockopt(udp_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    udp_addr.sin_family = AF_INET;
    udp_addr.sin_port = htons(12346);
    udp_addr.sin_addr.s_addr = INADDR_ANY; // Écoute sur toutes les interfaces

    ret = bind(udp_fd, (struct sockaddr*)&udp_addr, sizeof(udp_addr));
    if(ret == -1)
      {
        return -1;
      }
        int n = recvfrom(udp_fd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);
        if (n > 0) {
            buffer[n] = '\0';
            // On affiche le broadcast avec un tag spécial
            printf("\n Server: %s\n> ", buffer);
            fflush(stdout);
        }
    return 0;
}
int
net_quit (int socket)
{
  if(write(socket, "CLIENT: BYE",11) == -1) {
    return -1;
  }
  close(socket);
  return 0;
}
int
net_ping (int socket)
{
  if(write(socket, "CLIENT: PING",12) == -1) {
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
net_ask_new_game_with (int ID[3])
{
  (void) ID;
  return 0;
}

// F40
int
net_game_invite (int ID)
{
  (void) ID;
  return 0;
}
int
net_ask_player_history (int ID)
{
  (void) ID;
  return 0;
}
int
net_accept (int ID)
{
  (void) ID;
  return 0;
}
int
net_decline (int ID)
{
  (void) ID;
  return 0;
}
int
net_cancel (int ID)
{
  (void) ID;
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