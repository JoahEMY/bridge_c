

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
int join_server(char *host_ip, uint16_t port);
int server_list();
int quit_server(void);
int ping_server(void);

//F39
int ask_player_list();
int ask_scoreboard();
int ask_server_status();
int ask_new_game_with(int ID[3]);

//F40
int game_invite(int ID);
int ask_player_history(int ID);
int accept_game(int ID);
int decline_game(int ID);
int cancel_game(int ID);
int away_status(void);
int back_status(void);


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