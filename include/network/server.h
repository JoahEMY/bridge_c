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
#ifndef SERVER_H
#define SERVER.H

//Not definitive network function

//F38
int server_start(uint16_t port);
int server_stop(void);
int server_game_start(sockaddr_in client_ip[4]);

//F39
int players_list(sockaddr_in client_ip);
int scoreboard(sockaddr_in client_ip);
int server_status(sockaddr_in client_ip);

//F40
int transmit_invitation(sockaddr_in client_ip);
int send_player_history(sockaddr_in client_ip);
int transmit_invit_answer(sockaddr_in client_ip);
int set_status(sockaddr_in client_ip);
void update_player_history(sockaddr_in client_ip);


/*TODO in main and others :
    For F38:
        convert ip and port in string to dedicated structure
        interpret command
    For F39
        give players an ID
        stock Client address
        catch Client request in string, call the function, who read address and send to client some messages
        do a multiplayer version of the game (in game) with host and client version
        manage client status 
    For F40
        manage more client status
        
    

*/


#endif /* SERVER_H */