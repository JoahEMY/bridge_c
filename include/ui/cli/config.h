/**
 * @file config.h
 * @brief configuration information
 * @details this file manages the configuration information for every part of
 * the shell
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "stdbool.h"

typedef struct config_info
{
  bool verbose; // if the program is started with -v or --verbose
  bool debug;   // if the program is started with -d or --debug
  char *game_name;
  unsigned int seed;
  bool open_game;
  int max_games;
  int games_played; /**< Games completed in the current session. */
  char *ai_player;
  int ai_time;
  int turns_limit;
  int ai_expecti_depth;

  // Added for CLI specs
  char *shuffle_algo;
  bool gui;
  char *ai_mode;
  int ai_pimc_samples;
  char *ai_expecti_scoring;
  int server_port;
  bool daemon;
  bool blitz;
} config_info_t;

void load_bridgerc (config_info_t *config);
void free_config (config_info_t *config);

#endif