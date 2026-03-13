/**
 * @file config.h
 * @brief configuration information
 * @details this file manages the configuration information for every part of
 * the game, be it interfaces, games, ia, etc.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "stdbool.h"

typedef struct config_info
{
  bool verbose; // if the program is started with -v or --verbose
  bool debug;   // if the program is started with -d or --debug
  char *game_name;
} config_info_t;

#endif // CONFIG_H