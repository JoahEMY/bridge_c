#ifndef COMMAND_H
#define COMMAND_H

#define MAX_ARGS 32 // max argument for the shell

/**
 * @brief Prototype for shell command handler functions.
 * This function pointer type defines the standard interface for all
 * commands executed by the interactive shell.
 */
typedef int (*command_func_t) (int argc, char **argv, game_t **game);

typedef struct
{
  const char *name;        /** Nom de la commande (ex: "new") */
  command_func_t function; /** La fonction à appeler */
  const char *description; // Texte d'aide
} command_t;

int cmd_new (int argc, char *argv[], game_t **game);
int cmd_help (int argc, char *argv[], game_t **game);
int cmd_quit (int argc, char *argv[], game_t **game);
int cmd_load (int argc, char *argv[], game_t **game);
int cmd_save (int argc, char *argv[], game_t **game);
int cmd_shuffle (int argc, char *argv[], game_t **game);
int cmd_hint (int argc, char *argv[], game_t **game);
int cmd_undo (int argc, char *argv[], game_t **game);
int cmd_redo (int argc, char *argv[], game_t **game);
int cmd_show (int argc, char *argv[], game_t **game);
int cmd_set (int argc, char *argv[], game_t **game);

typedef void (*sub_command_func_t) (game_t *game);

typedef struct
{
  const char *name;
  sub_command_func_t function;
} sub_command_t;

void show_hand (game_t *game);
void show_score (game_t *game);
void show_history (game_t *game);
void show_config (game_t *game);

#endif // COMMAND_H