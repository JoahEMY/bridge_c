/**
 * @file config.h
 * @brief configuration information
 * @details this file manages the configuration information for every part of
 * the game
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "core/game.h"
#include "stdbool.h"
#include <gtk/gtk.h>

typedef struct config_info
{
  settings_t settings; /** Game engine settings (embedded) */
  bool verbose;
  char *game_name;
  bool open_game;
  int max_games;
  int games_played; /**< Games completed in the current session. */
  char *ai_player;
  bool local_ai_mode; /**< if the client is launched as an AI */
  int turns_limit;
  bool gui;
  int server_port;
  char *server_addr;
  int server_fd;
  bool daemon;
} config_info_t;

void load_bridgerc (config_info_t *config);
void free_config (config_info_t *config);

#endif