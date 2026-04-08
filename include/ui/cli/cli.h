/**
 * @file cli.h
 * @brief Core shell logic for Bridge.
 * @details This is where the basic functions for the cli are
 */

#ifndef CLI_H
#define CLI_H

#include "core/game.h"
#include "ui/utils/config.h"

/* Launches the command line interface */
int launch_cli (config_info_t *config, game_t *game);
int execute_command (char *line, game_t **game, config_info_t *config);
char *search_in_history (const char *search);
char *command_generator (const char *text, int state);
char *sub_command_generator (const char *text, int state);
char **command_completion (const char *text, int start, int end);

#endif // CLI_H