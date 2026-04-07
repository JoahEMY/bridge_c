#include "ui/gui/gui.h"
#include "ui/gui/window.h"

void
create_signals ()
{
  g_signal_new ("bid-made", GTK_TYPE_APPLICATION, G_SIGNAL_RUN_LAST, 0, NULL,
                NULL, NULL, G_TYPE_NONE, 0);
  g_signal_new (SIGNAL_CARD_PLAYED, GTK_TYPE_APPLICATION, G_SIGNAL_RUN_LAST, 0,
                NULL, NULL, NULL, G_TYPE_NONE, 0);
}

int
launch_gui (config_info_t *config)
{
  printf ("launch_gui 1\n");
  g_setenv ("GDK_BACKEND", "x11", 0);
  g_setenv ("GSK_RENDERER", "cairo", 0);
  create_signals ();
  game_t *game;

  game = game_new ();

  if (config->game_name)
    {
      load_from_file (game, config->game_name);
    }

  int window_status;
  printf ("launch_gui 2\n");
  window_status = launch_window (config, game);

  return window_status;
}