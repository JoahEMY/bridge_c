/**
 * @file server.h
 * @brief function relative to hosting a game
 */


#include <arpa/inet.h>
#include <asm-generic/socket.h>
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



int net_server_start(uint16_t port)
{
    if(port == 12346){
        printf("the port is used for the broadcast");
       return -1; 
    }
    int tcp_s,udp_s, connec, ret, yes = 1, bcast = 1;
    socklen_t len;
    struct sockaddr_in server_addr, client_addr, broadcast_addr;


    //create a tcp socket
    tcp_s = socket(AF_INET, SOCK_STREAM, 0);
    if(tcp_s == -1) return -1;

    //bind it to my server address
    ret = setsockopt(tcp_s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if(ret == -1) return -1;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    ret = bind(tcp_s, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if(ret == -1){
        printf("bind error, port maybe already use");
       return -1; 
    } 



    //create a udp socket
    udp_s = socket(AF_INET, SOCK_DGRAM, 0);
    if(udp_s == -1) return -1;

     //bind it to my server address
    ret = setsockopt(udp_s, SOL_SOCKET, SO_BROADCAST, &bcast, sizeof(bcast));
    if(ret == -1) return -1;
    memset(&broadcast_addr, 0, sizeof(broadcast_addr));
    broadcast_addr.sin_family = AF_INET;
    broadcast_addr.sin_port = htons(12346);
    broadcast_addr.sin_addr.s_addr = inet_addr("255.255.255.255");
    


    ret = listen(tcp_s, 1);
    if(ret == -1) return -1;



    return 0;

} 


int net_server_stop(int socket)
{
    close(socket);
    return 0;
} 


//F39
int net_server_game_start(struct sockaddr_in client_ip[4])
{
    return 0;
} 

int net_players_list(struct sockaddr_in client_ip)
{
    return 0;
} 
int net_scoreboard(struct sockaddr_in client_ip)
{
    return 0;
} 
int net_server_status(struct sockaddr_in client_ip)
{
    return 0;
} 

//F40
int net_transmit_invitation(struct sockaddr_in client_ip)
{
    return 0;
} 
int net_send_player_history(struct sockaddr_in client_ip)
{
    return 0;
} 
int net_transmit_invit_answer(struct sockaddr_in client_ip)
{
    return 0;
} 
int net_set_status(int ID)
{
    return 0;
} 
void net_update_player_history(struct sockaddr_in client_ip, char *arg, int value, bool incremente)
{

} 
