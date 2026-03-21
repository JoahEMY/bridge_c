/**
 * @file command.h
 * @brief Shell command definitions and handlers for the CLI (F5 framework).
 */

#ifndef COMMAND_H
#define COMMAND_H

#include "core/game.h"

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
 * @return 0 to continue execution, or a specific exit code.
 */
typedef int (*command_func_t) (int argc, char **argv, game_t **game);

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

/* --- Main Command Handlers --- */

/**
 * @brief Starts a new game.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_new (int argc, char *argv[], game_t **game);

/**
 * @brief Displays the help menu.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_help (int argc, char *argv[], game_t **game);

/**
 * @brief Quits the application.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_quit (int argc, char *argv[], game_t **game);

/**
 * @brief Loads a game state from a file (F21).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_load (int argc, char *argv[], game_t **game);

/**
 * @brief Saves the current game state to a file (F21).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_save (int argc, char *argv[], game_t **game);

/**
 * @brief Shuffles and deals a new hand.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_shuffle (int argc, char *argv[], game_t **game);

/**
 * @brief Provides a hint for the current play.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_hint (int argc, char *argv[], game_t **game);

/**
 * @brief Undoes the previous action (F13).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_undo (int argc, char *argv[], game_t **game);

/**
 * @brief Redoes an undone action (F13).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_redo (int argc, char *argv[], game_t **game);

/**
 * @brief Roots the 'show' subcommands.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_show (int argc, char *argv[], game_t **game);

/**
 * @brief Sets a configuration variable.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int cmd_set (int argc, char *argv[], game_t **game);

/* --- Sub-command Handlers (e.g., for 'show') --- */

/**
 * @brief Displays the current hand.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int show_hand (int argc, char **argv, game_t **game);

/**
 * @brief Displays the current score.
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int show_score (int argc, char **argv, game_t **game);

/**
 * @brief Displays the move history (F25).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int show_history (int argc, char **argv, game_t **game);

/**
 * @brief Displays the current configuration (F23).
 * @param argc Count of arguments.
 * @param argv Array of argument strings.
 * @param game Double pointer to the game state.
 * @return Exit status.
 */
int show_config (int argc, char **argv, game_t **game);

#endif // COMMAND_H