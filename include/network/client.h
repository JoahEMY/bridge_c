

/**
 * @file client.h
 * @brief function relative to client in a hosting a game
 */

#include "network_event.h"
#include "utils/utils.h"

#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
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
int net_join_server (char *host_ip, uint16_t port, net_events_t *events,
                     config_info_t *config);

int net_process_incoming (int fd, game_t *game, net_events_t *events,
                          config_info_t *config);

int handle_network_action (char *arg, game_t *game, config_info_t *config);

/**
 * @brief Logic for triggering the AI on the client side in network mode.
 * Checks if the local player (or the dummy controlled by the local player)
 * needs to move and sends the decision to the server.
 */
void network_trigger_ai (game_t *game, int socket_fd, config_info_t *config);

/**
 * @brief display the server list
 * @return a control integer for error,
 */
int net_list_local_servers (config_info_t *config);

/**
 * @brief close the connection with the server and go back to main menu
 * @param socket socket to send a message
 * @return a control integer for error,
 */
int net_quit (int socket, config_info_t *config);

/**
 * @brief ping the server where you are
 * @param socket socket to send a message
 * @return a control integer for error,
 */
int net_ping (int socket, game_t *game, config_info_t *config);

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
int net_ask_new_game_with (int ID[4], int socket, config_info_t *config);

/**
 * @brief Send a play card request to the server
 * @param socket_fd The client socket connected to the server
 * @param card The card the player wants to play
 * @return 1 on success, 0 on failure
 */
int net_play_card (int socket_fd, card_t card, config_info_t *config);

/**
 * @brief Send a bid request to the server
 * @param socket_fd The client socket connected to the server
 * @param bid The bid the player wants to make
 * @return 1 on success, 0 on failure
 */
int net_send_bid (int socket_fd, bid_t bid, config_info_t *config);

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