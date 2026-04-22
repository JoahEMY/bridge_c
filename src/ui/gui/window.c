#include "ui/gui/window.h"
#include "ui/cli/command.h"
#include "ui/gui/command.h"
#include "ui/gui/game_area.h"
#include "ui/gui/info_area.h"
#include "utils/utils.h"

void
apply_global_table_style ()
{
  GtkCssProvider *provider = gtk_css_provider_new ();

  // 1. Use 'load_from_path' (the modern replacement for load_from_data)
  gtk_css_provider_load_from_path (provider, "src/style/style.css");

  // 2. Add the provider to the default screen (modern approach)
  // This avoids using the deprecated gtk_widget_get_style_context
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

  // 2. THE GAME AREA (Left)
  set_game_area (main_layout, game, config);

  // 3. THE SIDE PANEL (Right)
  set_info_panel (main_layout, game, config);
}

void
activate (GtkApplication *game_app, gpointer activate_data)
{
  GtkWidget *window = gtk_application_window_new (game_app);
  gtk_window_set_title (GTK_WINDOW (window), "Bridge");
  gtk_window_maximize (GTK_WINDOW (window));
  activate_data_t *data = (activate_data_t *)activate_data;
  set_game_grid (GTK_WINDOW (window), data->game, data->config);

  set_shortcuts (window, data->game, data->config);
  gtk_window_present (GTK_WINDOW (window));
}

int
launch_window (config_info_t *config, game_t *game)
{
  (void)config;

  if (config->server_fd < 0)
    {
      apply_config_to_game (game, config);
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