/**
 * @file command.h
 * @brief Shell command definitions and handlers for the CLI (F5 framework).
 */

#ifndef CLI_COMMAND_H
#define CLI_COMMAND_H

#include "core/game.h"
#include "utils/config.h"

/** @brief Maximum number of arguments allowed for a single shell command. */
#define MAX_ARGS 32

/**
 * @brief Prototype for shell command handler functions.
 *
 * Each command function returns an integer status code:
 * 0 to continue, 2 to quit, etc.
 *
 * @param argc Number of arguments provided.
 * @param argv Array of argument strings.
 * @param game Double pointer to the current game state.
 * @param config Pointer to the configuration block.
 * @return 0 to continue execution, or a specific exit code.
 */
typedef int (*command_func_t) (int argc, char **argv, game_t **game,
                               config_info_t *config);

/**
 * @brief Structure representing a top-level shell command.
 */
typedef struct command
{
  const char *name;        /**< Command string (e.g., "new", "quit") */
  command_func_t function; /**< Pointer to the associated handler function */
  const char
      *description; /**< Brief help text explaining the command's usage */
} command_t;

extern command_t command_table[];
extern command_t sub_cmds[];

/**
 * @brief Apply CLI config settings to a game instance.
 * @param game   Pointer to the game to configure.
 * @param config Pointer to the config block (read-only).
 */
void apply_config_to_game (game_t *game, const config_info_t *config);

/* --- Main Command Handlers --- */

/**
 * @brief Starts a new game.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @param config Pointer to the config.
 * @return Exit status.
 */
int cmd_new (int argc, char *argv[], game_t **game, config_info_t *config);

/**
 * @brief Displays the help menu.
 */
int cmd_help (int argc, char *argv[], game_t **game, config_info_t *config);

/**
 * @brief Quits the application.
 */
int cmd_quit (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_load (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_save (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_shuffle (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_hint (int argc, char *argv[], game_t **game, config_info_t *config);

/**
 * @brief Undoes the previous action (F13).
 */
int cmd_undo (int argc, char *argv[], game_t **game, config_info_t *config);

/**
 * @brief Redoes an undone action (F13).
 */
int cmd_redo (int argc, char *argv[], game_t **game, config_info_t *config);

/**
 * @brief Clears the CLI.
 */
int cmd_clear (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_show (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_set (int argc, char *argv[], game_t **game, config_info_t *config);

/* --- Sub-command Handlers (e.g., for 'show') --- */

int show_hand (int argc, char **argv, game_t **game, config_info_t *config);
int show_score (int argc, char **argv, game_t **game, config_info_t *config);
int show_history (int argc, char **argv, game_t **game, config_info_t *config);
int show_config (int argc, char **argv, game_t **game, config_info_t *config);

/* Aliases */
int cmd_play (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_hand (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_bid (int argc, char *argv[], game_t **game, config_info_t *config);

int cmd_ping (int argc, char **argv, game_t **game, config_info_t *config);
#endif // CLI_COMMAND_H
