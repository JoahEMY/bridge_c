#include "ui/gui/gui.h"
#include "ui/gui/window.h"

int
launch_gui (config_info_t *config)
{
  g_setenv ("GDK_BACKEND", "x11", 0);
  g_setenv ("GSK_RENDERER", "cairo", 0);
  game_t *game;

  if (!config->game_name)
    {
      game = game_new ();
    }
  else
    {
      game = game_load (config->game_name);
    }

  (void)game;
  int window_status;

  window_status = launch_window (config);

  return window_status;
}