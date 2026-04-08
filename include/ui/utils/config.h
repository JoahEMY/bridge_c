/**
 * @file config.h
 * @brief configuration information
 * @details this file manages the configuration information for every part of
 * the game
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "stdbool.h"
#include <gtk/gtk.h>

typedef struct config_info
{
  bool verbose;
  bool debug;

  char *game_name;
  bool open_game;
  int max_games;
  int games_played; /**< Games completed in the current session. */
  char *ai_player;
  int ai_time;
  int turns_limit;
  int ai_expecti_depth;
  char *ai_mode;
  int ai_pimc_samples;
  char *ai_expecti_scoring;

  unsigned int seed;
  char *shuffle_algo;

  bool gui;

  int server_port;
  char *server_addr;
  int server_fd;
  bool daemon;
} config_info_t;

void load_bridgerc (config_info_t *config);
void free_config (config_info_t *config);

#endif