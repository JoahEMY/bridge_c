#ifndef NETWORK_CLI_H
#define NETWORK_CLI_H

#include "cli.h"
#include "network/client.h"

void cli_on_connected (int fd);
void cli_on_hand_received (hand_t hand);
void cli_on_bid_received (direction_t player, bid_t bid);
void cli_on_card_played (direction_t player, card_t card);
void cli_on_message (const char *msg);

int start_cli_client (config_info_t *config, game_t *game);

#endif // NETWORK_CLI_H