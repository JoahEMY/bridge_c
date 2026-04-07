#include "ui/gui/window.h"
#include "ui/gui/command.h"
#include "ui/gui/game_area.h"
#include "ui/gui/info_area.h"
#include "ui/utils/utils.h"

typedef struct
{
  game_t *game;
  config_info_t *config;
} activate_data_t;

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

void
activate (GtkApplication *game_app, gpointer activate_data)
{
  printf ("activate 1\n");
  GtkWidget *window = gtk_application_window_new (game_app);
  printf ("activate 2\n");
  gtk_window_set_title (GTK_WINDOW (window), "Bridge");
  gtk_window_maximize (GTK_WINDOW (window));
  printf ("activate 3\n");
  activate_data_t *data = (activate_data_t *)activate_data;
  set_game_grid (GTK_WINDOW (window), data->game, data->config);
  printf ("activate 4\n");
  set_shortcuts (window, data->game, data->config);
  printf ("activate 5\n");
  gtk_window_present (GTK_WINDOW (window));
}

int
launch_window (config_info_t *config, game_t *game)
{
  (void)config;

  game_deal (game);
  printf ("lauch_window 1\n");

  int argc = 1;
  char *argv[argc];
  argv[0] = "./bridge";
  GtkApplication *game_app
      = gtk_application_new ("com.bridge.test", G_APPLICATION_DEFAULT_FLAGS);
  int status;
  printf ("lauch_window 2\n");
  activate_data_t *data = g_new0 (activate_data_t, 1);
  data->config = config;
  data->game = game;

  g_signal_connect (G_APPLICATION (game_app), "activate",
                    G_CALLBACK (activate), data);
  printf ("lauch_window 3\n");
  status = g_application_run (G_APPLICATION (game_app), argc, argv);

  g_object_unref (game_app);

  return status;
}