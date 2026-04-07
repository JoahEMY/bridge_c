

/**
 * @file client.h
 * @brief function relative to client in a hosting a game
 */

#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#ifndef CLIENT_H
#define CLIENT_H

// Not definitive network function

// F38
/**
 * @brief Connect by socket to a server with his IP address and port
 * @param host_ip address of the server
 * @param port port of the server for the connection
 * @return a control integer for error,
 */
int net_join_server (char *host_ip, uint16_t port);

/**
 * @brief display the server list
 * @return a control integer for error,
 */
int net_server_list ();

/**
 * @brief close the connection with the server and go back to main menu
 * @param socket socket to send a message
 * @return a control integer for error,
 */
int net_quit (int socket);

/**
 * @brief ping the server where you are
 * @param socket socket to send a message
 * @return a control integer for error,
 */
int net_ping (int socket);

// F39
/**
 * @brief send a message to the server asking the player list
 * @return a control integer for error,
 */
int net_ask_player_list ();

/**
 * @brief send a message to the server asking the scoreboard
 * @return a control integer for error,
 */
int net_ask_scoreboard ();

/**
 * @brief send a message to the server asking the server status
 * @return a control integer for error,
 */
int net_ask_server_status ();

/**
 * @brief send a message asking a new game
 * @param ID ID of the player you want for the game, the order change the
 * direction for the game
 * @param socket socket of the server for send message
 * @return a control integer for error,
 */
int net_ask_new_game_with (int ID[3], int socket);

// F40
/**
 * @brief send a invitation to someone in the server
 * @param ID ID of the player you want to invite
 * @return a control integer for error,
 */
int net_invite (int ID);

/**
 * @brief send a message asking a player history
 * @param ID ID of the player you want see the history
 * @return a control integer for error,
 */
int net_ask_player_history (int ID);

/**
 * @brief send a message accepting a invite
 * @param ID ID of the player who send the invite
 * @return a control integer for error,
 */
int net_accept (int ID);

/**
 * @brief send a message refusing a invite
 * @param ID ID of the player who send the invite
 * @return a control integer for error,
 */
int net_decline (int ID);

/**
 * @brief send a message cancel a invite
 * @param ID ID of the player who send the invite
 * @return a control integer for error,
 */
int net_cancel (int ID);

/**
 * @brief send a message to the server to set the status in away
 * @return a control integer for error,
 */
int net_away (void);

/**
 * @brief send a message to the server to set the status in wait
 * @return a control integer for error,
 */
int net_back (void);

/*TODO in main and others :
    For F38:
        convert ip and port in string to dedicated structure
        interpret command
    For F39
        stock Client address
        catch Client request in string, call the function, who read address and
   send to client some messages do a multiplayer version of the game (in game)
   with host and client version manage client status For F40 manage more client
   status give players an ID


*/

#endif /* CLIENT_H */