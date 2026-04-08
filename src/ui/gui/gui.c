#include "ui/gui/gui.h"
#include "network/client.h"
#include "network/network_event.h"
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
launch_gui (config_info_t *config, game_t *game)
{
  g_setenv ("GDK_BACKEND", "x11", 0);
  g_setenv ("GSK_RENDERER", "cairo", 0);
  create_signals ();

  if (config->game_name)
    {
      load_from_file (game, config->game_name);
    }

  int window_status = launch_window (config, game);

  if (config && config->verbose)
    fprintf (stdout, "[INFO] GUI session ended. Goodbye!\n");
  return window_status;
}