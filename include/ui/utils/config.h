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

  /* UI/CLI specific fields */
  bool verbose;    /** if the program is started with -v or --verbose */
  char *game_name; /** Name of the game file to load */
  bool open_game;  /** Whether to open an existing game */
  int max_games;   /** Maximum number of games to play */
  char *ai_player; /** Which players are AI (e.g., "NESW") */
  bool gui;        /** Whether to use GUI mode */
  int server_port; /** Server port for network play */
  bool daemon;     /** Whether to run as daemon */
} config_info_t;

void load_bridgerc (config_info_t *config);
void free_config (config_info_t *config);

#endif