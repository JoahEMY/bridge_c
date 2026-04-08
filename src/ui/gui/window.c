#include "ui/gui/window.h"
#include "ui/gui/command.h"
#include "ui/gui/game_area.h"
#include "ui/gui/info_area.h"
#include "ui/utils/utils.h"

void
apply_global_table_style ()
{
  GtkCssProvider *provider = gtk_css_provider_new ();

  // 1. Utilisation de 'load_from_string' (la version moderne de
  // load_from_data)
  gtk_css_provider_load_from_path (provider, "src/style/style.css");

  // 2. On ajoute le provider à l'écran par défaut (méthode moderne)
  // Cela évite d'utiliser gtk_widget_get_style_context qui est déprécié
  gtk_style_context_add_provider_for_display (
      gdk_display_get_default (), GTK_STYLE_PROVIDER (provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  g_object_unref (provider);
}

void
set_game_grid (GtkWindow *window, game_t *game, config_info_t *config)
{
  apply_global_table_style ();

  // 1. LE CONTENEUR PRINCIPAL (Horizontal)
  GtkWidget *main_layout = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_window_set_child (window, main_layout);

  // 2. LA ZONE DE JEU (À gauche)
  set_game_area (main_layout, game, config);

  // 3. LE PANNEAU LATÉRAL (À droite)
  set_info_panel (main_layout, game, config);
}

gboolean on_network_message (GIOChannel *source, GIOCondition condition,
                             gpointer data);

void
activate (GtkApplication *game_app, gpointer activate_data)
{
  GtkWidget *window = gtk_application_window_new (game_app);
  gtk_window_set_title (GTK_WINDOW (window), "Bridge");
  gtk_window_maximize (GTK_WINDOW (window));
  activate_data_t *data = (activate_data_t *)activate_data;
  set_game_grid (GTK_WINDOW (window), data->game, data->config);

  // --- NOUVEAU : ÉCOUTE RÉSEAU ASYNCHRONE ---
  if (data->config->server_fd >= 0)
    {
      // 1. On transforme le FD en un canal lisible par GLib
      GIOChannel *channel = g_io_channel_unix_new (data->config->server_fd);

      // 2. On configure le canal pour qu'il n'attende pas (non-bloquant)
      g_io_channel_set_flags (channel, G_IO_FLAG_NONBLOCK, NULL);
      g_io_channel_set_encoding (channel, NULL, NULL); // On lit du texte brut

      // 3. On stocke game_app dans data si on en a besoin pour émettre les
      // signaux (ajoute GtkApplication *app; dans activate_data_t)
      data->app = game_app;

      // 4. On dit à GTK : "Si tu reçois des données (G_IO_IN), appelle
      // on_network_message"
      g_io_add_watch (channel, G_IO_IN | G_IO_HUP | G_IO_ERR,
                      on_network_message, data);

      // On libère la référence locale (GTK la garde en mémoire grâce au watch)
      g_io_channel_unref (channel);
    }
  // ------------------------------------------

  set_shortcuts (window, data->game, data->config);
  gtk_window_present (GTK_WINDOW (window));
}

int
launch_window (config_info_t *config, game_t *game)
{
  (void)config;

  if (config->server_fd < 0)
    {
      game_deal (game);
    }

  int argc = 1;
  char *argv[argc];
  argv[0] = "./bridge";
  GtkApplication *game_app
      = gtk_application_new ("com.bridge.test", G_APPLICATION_DEFAULT_FLAGS);
  int status;
  activate_data_t *data = g_new0 (activate_data_t, 1);
  data->config = config;
  data->game = game;

  g_signal_connect (G_APPLICATION (game_app), "activate",
                    G_CALLBACK (activate), data);
  status = g_application_run (G_APPLICATION (game_app), argc, argv);

  g_object_unref (game_app);

  return status;
}