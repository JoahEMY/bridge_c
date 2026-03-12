/**
 * @file server.h
 * @brief function relative to hosting a game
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
int server_start(uint16_t port)
{
    return 0;
} 
int server_stop(void)
{
    return 0;
} 
int server_game_start(struct sockaddr_in client_ip[4])
{
    return 0;
} 

//F39
int players_list(struct sockaddr_in client_ip)
{
    return 0;
} 
int scoreboard(struct sockaddr_in client_ip)
{
    return 0;
} 
int server_status(struct sockaddr_in client_ip)
{
    return 0;
} 

//F40
int transmit_invitation(struct sockaddr_in client_ip)
{
    return 0;
} 
int send_player_history(struct sockaddr_in client_ip)
{
    return 0;
} 
int transmit_invit_answer(struct sockaddr_in client_ip)
{
    return 0;
} 
int set_status(struct sockaddr_in client_ip)
{
    return 0;
} 
void update_player_history(struct sockaddr_in client_ip)
{
    return 0;
} 
