#include "ui/cli/cli.h"
#include "ui/cli/command.h"
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

command_t command_table[] = {
  { "new", cmd_new,
    "new [ARGS] : Lance une nouvelle partie, si des arguments sont ajoutés il "
    "est possible de jouer contre une IA, de choisir sa couleur, etc." },
  { "help", cmd_help, "help [CMD] : Affiche l’aide du shell ou de ’CMD’." },
  { "quit", cmd_quit, "quit : Quitte le programme." },
  { "load", cmd_load, "load FILE : Charge une partie depuis un fichier." },
  { "save", cmd_save, "save FILE : Sauvegarde la partie en cours." },
  { "shuffle", cmd_shuffle, "shuffle : Mélange les cartes du jeu." },
  { "hint", cmd_hint, "hint : Affiche un conseil pour le coup à jouer." },
  { "undo", cmd_undo, "undo [N] : Annule le dernier coup joué (ou les N)." },
  { "redo", cmd_redo, "redo [N] : Rejoue le dernier coup annulé (ou les N)." },
  { "show", cmd_show,
    "show hand : Affiche la main actuelle du joueur.\n"
    "show score : Affiche le score actuel des joueurs.\n"
    "show history : Affiche l’historique des coups joués.\n"
    "show configuration : Affiche la configuration." },
  { "set", cmd_set,
    "set PARAM=VALUE : Change la configuration courante, par exemple : ’set "
    "debug = true’." },
  { NULL, NULL, NULL } // Sentinelle pour marquer la fin
};

int
cmd_new (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_help (int argc, char **argv)
{
  (void)argc;
  (void)argv;
  for (int i = 0; command_table[i].description != NULL; i++)
    {
      fprintf (stdout, "%s\n", command_table[i].description);
    }
  return 0;
}

int
cmd_quit (int argc, char **argv)
{
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 1;
}

int
cmd_load (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_save (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_shuffle (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_hint (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_undo (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_redo (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_show (int argc, char **argv)
{
  if (argc != 2)
    {
      fprintf (stderr, "Usage : show [hand|score|history|configuration]\n");
      return 0;
    }
  // TODO
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
cmd_set (int argc, char **argv)
{
  // TODO
  (void)argc;
  fprintf (stdout, "%s", argv[0]);
  return 0;
}

int
execute_command (char *line)
{
  if (line == NULL)
    {
      return 0;
    }

  char *argv[MAX_ARGS];
  int argc = 0;

  char *separators = " \n";
  char *token = strtok (line, separators);
  while (token != NULL)
    {
      if (argc < MAX_ARGS - 1)
        {
          argv[argc++] = token;
        }
      else
        {
          fprintf (stderr, "ERROR : Too many arguments (max is %d)\n",
                   MAX_ARGS);
          return 0;
        }
      token = strtok (NULL, " \n");
    }
  argv[argc] = NULL;

  for (int i = 0; command_table[i].name != NULL; i++)
    {
      if (strcmp (argv[0], command_table[i].name) == 0)
        {
          return command_table[i].function (argc, argv);
        }
    }
  fprintf (
      stderr,
      "ERROR : Unknown command %s. Type 'help' to see all suported command\n",
      argv[0]);
  return 0;
}

int
launch_cli (config_info_t config)
{
  printf ("--- Bridge CLI Mode ---\n");
  printf ("Type 'help' for commands or 'exit' to quit.\n");

  char *line;
  int stop = 0;

  if (!config.game_name)
    {
      // START NEW GAME
    }
  else
    {
      // LOAD GIVEN GAME
    }

  while (!stop)
    {
      line = readline ("bridge> ");

      if (*line)
        {
          stop = execute_command (line);
        }

      free (line);
    }

  return EXIT_SUCCESS;
}