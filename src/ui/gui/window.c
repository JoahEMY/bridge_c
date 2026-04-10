#include "ui/gui/window.h"
#include "ui/gui/command.h"
#include "ui/gui/game_area.h"
#include "ui/gui/info_area.h"
#include "utils/utils.h"

void
apply_global_table_style ()
{
  GtkCssProvider *provider = gtk_css_provider_new ();

  // 1. Using 'load_from_path' (the modern version of
  // load_from_data)
  gtk_css_provider_load_from_path (provider, "src/style/style.css");

  // 2. Add the provider to the default display (modern method)
  // This avoids using gtk_widget_get_style_context which is deprecated
  gtk_style_context_add_provider_for_display (
      gdk_display_get_default (), GTK_STYLE_PROVIDER (provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  g_object_unref (provider);
}

void
set_game_grid (GtkWindow *window, game_t *game, config_info_t *config)
{
  apply_global_table_style ();

  // 1. THE MAIN CONTAINER (Horizontal)
  GtkWidget *main_layout = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_window_set_child (window, main_layout);

  // 2. THE GAME AREA (On the left)
  set_game_area (main_layout, game, config);

  // 3. THE SIDE PANEL (On the right)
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

  // --- NEW: ASYNCHRONOUS NETWORK LISTENING ---
  if (data->config->server_fd >= 0)
    {
      // 1. Transform the FD into a GLib readable channel
      GIOChannel *channel = g_io_channel_unix_new (data->config->server_fd);

      // 2. Configure the channel so it doesn't wait (non-blocking)
      g_io_channel_set_flags (channel, G_IO_FLAG_NONBLOCK, NULL);
      g_io_channel_set_encoding (channel, NULL,
                                 NULL); // We are reading raw text

      // 3. Store game_app in data if we need it to emit
      // signals (add GtkApplication *app; in activate_data_t)
      data->app = game_app;

      // 4. Tell GTK: "If you receive data (G_IO_IN), call
      // on_network_message"
      g_io_add_watch (channel, G_IO_IN | G_IO_HUP | G_IO_ERR,
                      on_network_message, data);

      // Free the local reference (GTK keeps it in memory thanks to the watch)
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