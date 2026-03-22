#ifndef COMMAND_H
#define COMMAND_H

#include "core/game.h"
#include "ui/utils/config.h"

/** @brief Maximum number of arguments allowed for a single shell command. */
#define MAX_ARGS 32

/**
 * @brief Prototype for shell command handler functions.
 * * Each command function returns an integer status code:
 * 0 to continue, 2 to quit, etc.
 */
typedef int (*command_func_t) (int argc, char **argv, game_t **game,
                               config_info_t *config);

/**
 * @brief Structure representing a top-level shell command.
 */
typedef struct
{
  const char *name;        /**< Command string (e.g., "new", "quit") */
  command_func_t function; /**< Pointer to the associated handler function */
  const char
      *description; /**< Brief help text explaining the command's usage */
} command_t;

extern command_t command_table[];
extern command_t sub_cmds[];

/* --- Main Command Handlers --- */

int cmd_new (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_help (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_quit (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_load (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_save (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_shuffle (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_hint (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_undo (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_redo (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_show (int argc, char *argv[], game_t **game, config_info_t *config);
int cmd_set (int argc, char *argv[], game_t **game, config_info_t *config);

/* --- Sub-command Handlers (e.g., for 'show') --- */

int show_hand (int argc, char **argv, game_t **game, config_info_t *config);
int show_score (int argc, char **argv, game_t **game, config_info_t *config);
int show_history (int argc, char **argv, game_t **game, config_info_t *config);
int show_config (int argc, char **argv, game_t **game, config_info_t *config);

#endif // COMMAND_H