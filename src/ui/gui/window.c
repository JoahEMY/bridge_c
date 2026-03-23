#include "ui/gui/window.h"
#include "ui/utils/utils.h"

void
apply_green_tapis_style (GtkWidget *widget)
{
  GtkCssProvider *provider = gtk_css_provider_new ();

  // 1. Utilisation de 'load_from_string' (la version moderne de
  // load_from_data)
  gtk_css_provider_load_from_string (
      provider, ".tapis-vert { "
                "   background-color: #2e7d32; "
                "   border: 3px solid #1b5e20; "
                "   border-radius: 20px; "
                "}"
                ".card-rotated { "
                "   transform: rotate(90deg); " // Fait pivoter la carte de 90°
                "}");

  // 2. On ajoute le provider à l'écran par défaut (méthode moderne)
  // Cela évite d'utiliser gtk_widget_get_style_context qui est déprécié
  gtk_style_context_add_provider_for_display (
      gdk_display_get_default (), GTK_STYLE_PROVIDER (provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  // 3. On donne le nom de la classe au widget
  gtk_widget_add_css_class (widget, "tapis-vert");

  g_object_unref (provider);
}

void
set_game_grid (GtkWindow *window)
{
  // 1. Central grid creation
  GtkWidget *grid = gtk_grid_new ();
  gtk_grid_set_row_spacing (GTK_GRID (grid), 10);
  gtk_grid_set_column_spacing (GTK_GRID (grid), 30);
  gtk_widget_set_halign (grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (grid, GTK_ALIGN_CENTER);

  gtk_window_set_child (GTK_WINDOW (window), grid);

  // 2. Création des zones (Placeholders pour les mains)
  // Nord (Haut)
  GtkWidget *north_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_valign (north_hand, GTK_ALIGN_END); // Collé au tapis

  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("", "Back");
      if (i > 0)
        gtk_widget_set_margin_start (card, -65);
      gtk_box_append (GTK_BOX (north_hand), card);
    }
  gtk_grid_attach (GTK_GRID (grid), north_hand, 1, 0, 1, 1);

  // Ouest (Gauche) - Orientation verticale
  GtkWidget *west_hand = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign (west_hand,
                         GTK_ALIGN_END); // Collé au bord gauche du tapis

  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("", "Back");
      gtk_widget_add_css_class (card, "card-rotated"); // Rotation 90°

      if (i > 0)
        {
          // Comme elles sont couchées, elles sont plus larges que hautes.
          // On réduit l'espace vertical entre elles.
          gtk_widget_set_margin_top (card, -95);
        }
      gtk_box_append (GTK_BOX (west_hand), card);
    }
  gtk_grid_attach (GTK_GRID (grid), west_hand, 0, 1, 1, 1);

  // Est (Droite) - Orientation verticale
  GtkWidget *east_hand = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign (east_hand, GTK_ALIGN_START);

  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("", "Back");
      gtk_widget_add_css_class (card, "card-rotated"); // Rotation 90°

      if (i > 0)
        {
          // Comme elles sont couchées, elles sont plus larges que hautes.
          // On réduit l'espace vertical entre elles.
          gtk_widget_set_margin_top (card, -95);
        }
      gtk_box_append (GTK_BOX (east_hand), card);
    }
  gtk_grid_attach (GTK_GRID (grid), east_hand, 2, 1, 1, 1);

  // Sud (Bas - Ta main)
  GtkWidget *south_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_halign (south_hand, GTK_ALIGN_CENTER);
  gtk_widget_set_margin_bottom (south_hand, 20);

  // Exemple : On affiche tout le jeu de Pique (Spade)
  const char *values[]
      = { "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A" };
  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("spade", values[i]);
      if (i > 0)
        {
          gtk_widget_set_margin_start (
              card, -60); // Ajuste selon la largeur de tes PNG
        }

      gtk_box_append (GTK_BOX (south_hand), card);
    }

  gtk_grid_attach (GTK_GRID (grid), south_hand, 1, 2, 1, 1);

  // 3. Le Tapis Central
  GtkWidget *center_table = gtk_frame_new (NULL);
  gtk_widget_set_size_request (center_table, 400, 300);

  apply_green_tapis_style (center_table);
  // ASTUCE : Pour que le tapis "pousse" les cartes vers le bas
  // et les placeholders vers le haut (quand tu les décommenteras)
  gtk_widget_set_vexpand (center_table, TRUE);

  gtk_grid_attach (GTK_GRID (grid), center_table, 1, 1, 1, 1);
}

void
activate (GtkApplication *game_app, gpointer data)
{
  (void)data;
  GtkWidget *window = gtk_application_window_new (game_app);

  gtk_window_set_title (GTK_WINDOW (window), "Bridge");
  gtk_window_maximize (GTK_WINDOW (window));

  set_game_grid (GTK_WINDOW (window));

  gtk_window_present (GTK_WINDOW (window));
}

int
launch_window (config_info_t *config)
{
  (void)config;
  int argc = 1;
  char *argv[argc];
  argv[0] = "./bridge";
  GtkApplication *game_app
      = gtk_application_new ("com.bridge.test", G_APPLICATION_DEFAULT_FLAGS);
  int status;

  g_signal_connect (G_APPLICATION (game_app), "activate",
                    G_CALLBACK (activate), NULL);

  status = g_application_run (G_APPLICATION (game_app), argc, argv);

  g_object_unref (game_app);

  return status;
}