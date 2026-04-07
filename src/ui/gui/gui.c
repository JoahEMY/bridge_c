#include "ui/gui/gui.h"
#include "network/client.h"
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
  g_setenv ("GDK_BACKEND", "x11", 0);
  g_setenv ("GSK_RENDERER", "cairo", 0);
  create_signals ();
  game_t *game = game_new ();

  if (config->game_name)
    {
      load_from_file (game, config->game_name);
    }

  // --- NOUVEAU : CONNEXION AU SERVEUR ---
  if (config->server_addr != NULL)
    {
      if (config->verbose)
        printf ("[INFO] Tentative de connexion à %s:%d...\n",
                config->server_addr, config->server_port);

      config->server_fd
          = net_join_server (config->server_addr, config->server_port);

      if (config->server_fd < 0)
        {
          fprintf (stderr,
                   "[ERREUR] Impossible de se connecter au serveur.\n");
          // Tu pourrais afficher une pop-up GTK ici, mais pour l'instant on
          // quitte
          return 1;
        }
      printf ("[INFO] Connecté au serveur avec succès ! (FD: %d)\n",
              config->server_fd);
    }
  else
    {
      config->server_fd = -1; // Mode local
    }
  // ----------------------------------------

  int window_status = launch_window (config, game);
  return window_status;
}