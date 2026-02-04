#include "ui/cli/cli.h"
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int
execute_command (char *line)
{
  if (strcmp (line, "exit") == 0 || strcmp (line, "quit") == 0)
    {
      return 1;
    }
    return 0;
}

int
launch_cli (void)
{
  printf ("--- Bridge CLI Mode ---\n");
  printf ("Type 'help' for commands or 'exit' to quit.\n");

  char *line;
  int stop = 0;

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