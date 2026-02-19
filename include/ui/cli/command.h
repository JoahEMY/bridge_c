#ifndef COMMAND_H
#define COMMAND_H

#define MAX_ARGS 32 // max argument for the shell

/**
 * @brief Prototype for shell command handler functions.
 * This function pointer type defines the standard interface for all
 * commands executed by the interactive shell.
 */
typedef int (*command_func_t) (int argc, char **argv);

typedef struct
{
  const char *name;        /** Nom de la commande (ex: "new") */
  command_func_t function; /** La fonction à appeler */
  const char *description; // Texte d'aide
} command_t;

int cmd_new (int argc, char *argv[]);
int cmd_help (int argc, char *argv[]);
int cmd_quit (int argc, char *argv[]);
int cmd_load (int argc, char *argv[]);
int cmd_save (int argc, char *argv[]);
int cmd_shuffle (int argc, char *argv[]);
int cmd_hint (int argc, char *argv[]);
int cmd_undo (int argc, char *argv[]);
int cmd_redo (int argc, char *argv[]);
int cmd_show (int argc, char *argv[]);
int cmd_set (int argc, char *argv[]);

#endif // COMMAND_H