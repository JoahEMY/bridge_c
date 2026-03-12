/**
 * @file client.h
 * @brief function relative to client in a hosting a game
 */

#include <arpa/inet.h>
#include <stdio.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <stdbool.h>
#include <unistd.h>


//F38
int join_server(char *host_ip, uint16_t port)
{
    int s, ret;
    struct sockaddr_in server_addr;


    //create a tcp socket
    s = socket(AF_INET, SOCK_STREAM, 0);
    if(s == -1) return -1;

    //fill a structure with the server's address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(host_ip);
} 
int server_list()
{
    return 0;
} 
int quit_server(void)
{
    return 0;
} 
int ping_server(void)
{
    return 0;
} 

//F39
int ask_player_list()
{
    return 0;
} 
int ask_scoreboard()
{
    return 0;
} 
int ask_server_status()
{
    return 0;
} 
int ask_new_game_with(int ID[3])
{
    return 0;
} 

//F40
int game_invite(int ID)
{
    return 0;
} 
int ask_player_history(int ID)
{
    return 0;
} 
int accept_game(int ID)
{
    return 0;
} 
int decline_game(int ID)
{
    return 0;
} 
int cancel_game(int ID)
{
    return 0;
} 
int away_status(void)
{
    return 0;
} 
int back_status(void)
{
    return 0;
} 