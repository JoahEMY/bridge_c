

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
#ifndef CLIENT_H
#define CLIENT.H

//Not definitive network function

//F38
int net_join_server(char *host_ip, uint16_t port);
int net_server_list();
int net_quit(void);
int net_ping(void);

//F39
int net_ask_player_list();
int net_ask_scoreboard();
int net_ask_server_status();
int net_ask_new_game_with(int ID[3]);

//F40
int net_invite(int ID);
int net_ask_player_history(int ID);
int net_accept(int ID);
int net_decline(int ID);
int net_cancel(int ID);
int net_away(void);
int net_back(void);


/*TODO in main and others :
    For F38:
        convert ip and port in string to dedicated structure
        interpret command
    For F39
        stock Client address
        catch Client request in string, call the function, who read address and send to client some messages
        do a multiplayer version of the game (in game) with host and client version
        manage client status 
    For F40
        manage more client status
        give players an ID
    

*/


#endif /* CLIENT_H */