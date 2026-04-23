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

static GtkWidget *
create_menu_bar ()
{
  GMenu *menubar = g_menu_new ();

  // --- Menu "File" ---
  GMenu *file_menu = g_menu_new ();
  g_menu_append (file_menu, "New Game", "win.new_game");
  g_menu_append (file_menu, "Load Game...", "win.load_game");
  g_menu_append (file_menu, "Save Game...", "win.save_game");

  // Petit séparateur logique avant Quit
  GMenu *quit_section = g_menu_new ();
  g_menu_append (quit_section, "Quit", "win.quit");
  g_menu_append_section (file_menu, NULL, G_MENU_MODEL (quit_section));

  g_menu_append_submenu (menubar, "File", G_MENU_MODEL (file_menu));

  // --- Menu "Edit" / "Game" ---
  GMenu *edit_menu = g_menu_new ();
  g_menu_append (edit_menu, "Undo", "win.undo");
  g_menu_append (edit_menu, "Redo", "win.redo");

  GMenu *config_section = g_menu_new ();
  g_menu_append (config_section, "Configuration...", "win.show_config");
  g_menu_append_section (edit_menu, NULL, G_MENU_MODEL (config_section));

  g_menu_append_submenu (menubar, "Edit", G_MENU_MODEL (edit_menu));

  // Instanciation de la barre de menus GTK4
  GtkWidget *menu_bar_widget
      = gtk_popover_menu_bar_new_from_model (G_MENU_MODEL (menubar));

  // Nettoyage des modèles (ils sont référencés par le widget)
  g_object_unref (menubar);
  g_object_unref (file_menu);
  g_object_unref (quit_section);
  g_object_unref (edit_menu);
  g_object_unref (config_section);

  return menu_bar_widget;
}

void
set_game_grid (GtkWindow *window, game_t *game, config_info_t *config)
{
  apply_global_table_style ();

  // 1. LE CONTENEUR RACINE (Vertical)
  // Il contiendra la barre de menu en haut, et l'aire de jeu en bas.
  GtkWidget *root_vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_window_set_child (window, root_vbox);

  // 2. LA BARRE DE MENUS
  GtkWidget *menu_bar = create_menu_bar ();
  gtk_box_append (GTK_BOX (root_vbox), menu_bar);

  // 3. LA ZONE PRINCIPALE DU JEU (Horizontal)
  GtkWidget *main_layout = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_vexpand (main_layout,
                          TRUE); // Pour prendre tout l'espace sous le menu
  gtk_box_append (GTK_BOX (root_vbox), main_layout);

  // 4. L'AIRE DE JEU (Gauche) et LE PANNEAU D'INFO (Droite)
  set_game_area (main_layout, game, config);
  set_info_panel (main_layout, game, config);
}

void
activate (GtkApplication *game_app, gpointer activate_data)
{
  GtkWidget *window = gtk_application_window_new (game_app);
  gtk_window_set_title (GTK_WINDOW (window), "Bridge");
  gtk_window_maximize (GTK_WINDOW (window));

  activate_data_t *data = (activate_data_t *)activate_data;

  // Initialisation de la grille et de l'UI
  set_game_grid (GTK_WINDOW (window), data->game, data->config);

  // Initialisation des Actions de la fenêtre (Menu + Raccourcis)
  setup_window_actions (GTK_APPLICATION_WINDOW (window), data->game,
                        data->config);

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