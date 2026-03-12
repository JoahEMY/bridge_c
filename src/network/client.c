/**
 * @file client.h
 * @brief function relative to client in a hosting a game
 */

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
int join(struct sockaddr_in host_ip, uint16_t port)
{
    return 0;
} 
int server_list()
{
    return 0;
} 
int quit(void)
{
    return 0;
} 
int ping(void)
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
int invite(int ID)
{
    return 0;
} 
int ask_player_history(int ID)
{
    return 0;
} 
int accept(int ID)
{
    return 0;
} 
int decline(int ID)
{
    return 0;
} 
int cancel(int ID)
{
    return 0;
} 
int away(void)
{
    return 0;
} 
int back(void)
{
    return 0;
} 