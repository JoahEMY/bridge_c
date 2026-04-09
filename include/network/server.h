/**
 * @file server.h
 * @brief function relative to hosting a game
 */

#include "ui/utils/utils.h"

#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#ifndef SERVER_H
#define SERVER_H

// Not definitive network function

// F38
/**
 * @struct client_t
 * @brief a stocking structure for server for communicate to client
 */
typedef struct client
{
  int ID;
  struct sockaddr_in addr;
  int FD;
  int status;
} client_t;

/**
 * @struct bridge_table_t
 * @brief The Single Source of Truth for the network game.
 * Represents the virtual table where 4 players sit.
 */
typedef struct
{
  game_t *game;          /**< The unique central game instance */
  int player_fds[4];     /**< Sockets for N, E, S, W (Indices 0 to 3) */
  int players_connected; /**< Number of currently connected players */
  bool game_started;     /**< Is the game running? */
} bridge_table_t;

/**
 * @brief launch a server with a user defined TCP port.
 * @param config the game config where the port will be extracted
 * @param server_name the server name which will be broadcasted
 * @param config for launch a game passing by the server with configuration
 * determined in launche
 * @return a control integer for socket or binding error,
 */
int net_server_start (config_info_t *config, char *server_name, game_t *game);

/**
 * @brief close the server, by close
 * @param socket_tcp close the tcp connection, by close his file descriptor
 * @param socket_udp close the udp broadcast, by close his file descriptor
 */
void net_server_stop (int socket_tcp, int socket_udp);

// --- Factorized Helpers (Exposed for testing/clarity) ---
void table_broadcast (bridge_table_t *table, const char *msg,
                      config_info_t *config);

void table_start_game (bridge_table_t *table, config_info_t *config);

void table_handle_disconnect (bridge_table_t *table, int player_idx,
                              config_info_t *config);

void table_process_action (bridge_table_t *table, int player_idx, char *msg,
                           config_info_t *config);

/**
 * @brief start a game with specified players in the server
 * @param client_ip Address of all player possible, NULL means IA (or local if
 * not implemented)
 * @return a control integer for error,
 */
int net_server_game_start (struct sockaddr_in client_ip[4]);

/**
 * @brief send the player list to a client who asked
 * @param client_ip address of the asking client
 * @return a control integer for error,
 */
int net_players_list (struct sockaddr_in client_ip);

/**
 * @brief send scoreboard to asking client
 * @param client_ip address of the asking client
 * @return a control integer for error,
 */
int net_scoreboard (struct sockaddr_in client_ip);

/**
 * @brief send server status to asking client
 * @param client liste of all client
 * @param FD socket FD of the asking client
 * @param port character chain coresponding source port
 * @param size max client allowed
 * @return a control integer for error,
 */
int net_server_status (client_t *client, int FD, char port[6], int size,
                       int nb_game);

// F40
/**
 * @brief send invitation to client to another client
 * @param client_ip address of the receiver client
 * @return a control integer for error,
 */
int net_transmit_invitation (struct sockaddr_in client_ip);

/**
 * @brief send player record to asking client
 * @param client_ip address of the asking client
 * @return a control integer for error,
 */
int net_send_player_history (struct sockaddr_in client_ip);

/**
 * @brief send scoreboard to asking client
 * @param client_ip address of the asking client
 * @return a control integer for error,
 */
int net_transmit_invit_answer (struct sockaddr_in client_ip);

/**
 * @brief change the status of a client
 * @param ID Id of the client
 * @return a control integer for error,
 */
int net_set_status (int ID);

/**
 * @brief write in a file record for the player
 * @param client_ip address of the client
 * @param arg argument to change
 * @param value new value
 * @param incremente true if it's an operation to the current value, false if
 * it's a total new value
 * @return a control integer for file error,
 */
void net_update_player_history (struct sockaddr_in client_ip, char *arg,
                                int value, bool incremente);

void broadcast_move (game_t *game, char *type, int arg1, int arg2);
/*TODO in main and others :
    For F38:
        convert ip and port in string to dedicated structure
        interpret command
    For F39
        give players an ID
        stock Client address
        catch Client request in string, call the function, who read address and
   send to client some messages do a multiplayer version of the game (in game)
   with host and client version manage client status For F40 manage more client
   status



*/

#endif /* SERVER_H */