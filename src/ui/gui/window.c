#include "ui/gui/window.h"
#include "ui/utils/utils.h"

void
apply_global_table_style ()
{
  GtkCssProvider *provider = gtk_css_provider_new ();

  // 1. Utilisation de 'load_from_string' (la version moderne de
  // load_from_data)
  gtk_css_provider_load_from_string (
      provider, /* Le fond de l'application */
      ".main-background { "
      "   background-color: #f108be; "
      "} "
      /* La zone de jeu*/
      ".game-area { "
      "   background-color: #059c23;"
      "   border: 2px solid rgb(255, 0, 0); "
      " }"
      /* Le carré central (le pli) */
      ".center-pile { "
      "   background-color: #2e7d32; " /* Vert un peu plus clair */
      "   border: 2px solid rgba(255,255,255,0.1); "
      "   border-radius: 15px; "
      "   box-shadow: inset 0 0 20px rgba(0,0,0,0.3); "
      "} "
      /* Les cartes pour qu'elles ressortent */
      "picture { "
      "   filter: drop-shadow(2px 4px 6px rgba(0,0,0,0.5)); "
      "} "
      ".card-rotated { "
      "   transform: rotate(90deg); " // Fait pivoter la carte de 90°
      "}"
      ".sidebar-style { "
      "   background-color: #f5f5f5; "   // Gris très clair / blanc cassé
      "   border-left: 2px solid #333; " // Une petite séparation noire
      "   padding: 15px; "
      "}");

  // 2. On ajoute le provider à l'écran par défaut (méthode moderne)
  // Cela évite d'utiliser gtk_widget_get_style_context qui est déprécié
  gtk_style_context_add_provider_for_display (
      gdk_display_get_default (), GTK_STYLE_PROVIDER (provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  g_object_unref (provider);
}

void
set_north_hand (GtkWidget *grid)
{
  GtkWidget *north_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_margin_start (north_hand, 65);
  gtk_widget_set_valign (north_hand, GTK_ALIGN_END); // Collé au tapis

  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("", "Back");
      gtk_widget_set_margin_start (card, -65);
      gtk_box_append (GTK_BOX (north_hand), card);
    }
  gtk_grid_attach (GTK_GRID (grid), north_hand, 1, 0, 1, 1);
}

void
set_east_hand (GtkWidget *grid)
{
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
}

void
set_west_hand (GtkWidget *grid)
{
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
}

void
set_south_hand (GtkWidget *grid)
{
  GtkWidget *south_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_margin_start (south_hand, 65);
  gtk_widget_set_halign (south_hand, GTK_ALIGN_CENTER);
  gtk_widget_set_margin_bottom (south_hand, 20);

  // Exemple : On affiche tout le jeu de Pique (Spade)
  const char *values[]
      = { "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A" };
  for (int i = 0; i < 13; i++)
    {
      GtkWidget *card = create_card_from_png ("spade", values[i]);

      gtk_widget_set_margin_start (card, -65);

      gtk_box_append (GTK_BOX (south_hand), card);
    }

  gtk_grid_attach (GTK_GRID (grid), south_hand, 1, 2, 1, 1);
}

void
set_game_grid (GtkWindow *window)
{
  // Appliquer le style global
  apply_global_table_style ();
  gtk_widget_add_css_class (GTK_WIDGET (window), "main-background");

  GtkWidget *main_grid = gtk_grid_new ();
  gtk_grid_set_column_homogeneous (GTK_GRID (main_grid), TRUE);
  gtk_grid_set_row_homogeneous (GTK_GRID (main_grid), TRUE);

  // // 1. Le conteneur horizontal (Jeu | Sidebar)
  // GtkWidget *main_layout = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  // gtk_window_set_child (window, main_layout);

  // // Paramètres : label (NULL), xalign (0.0 pour coller à gauche), yalign
  // // (0.5), ratio (1.0), obey_child (FALSE)
  // GtkWidget *aspect_frame = gtk_aspect_frame_new (0.0, 0.5, 1.0, FALSE);

  // // On veut qu'il occupe toute la hauteur, mais il ne doit pas "pousser" en
  // // largeur
  // gtk_widget_set_vexpand (aspect_frame, TRUE);
  // gtk_widget_set_hexpand (aspect_frame, FALSE);

  // // On l'ajoute au layout principal
  // gtk_box_append (GTK_BOX (main_layout), aspect_frame);

  // // 2. La Zone de Jeu (Vert)
  GtkWidget *game_area = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (game_area, "game-area"); // Fond vert
  // gtk_aspect_frame_set_child (GTK_ASPECT_FRAME (aspect_frame), game_area);
  gtk_widget_set_hexpand (game_area, TRUE);
  gtk_widget_set_vexpand (game_area, TRUE);

  gtk_grid_attach (GTK_GRID (main_grid), game_area, 1, 1, 2, 1);
  gtk_grid_attach (GTK_GRID (main_grid),
                   gtk_box_new (GTK_ORIENTATION_VERTICAL, 0), 0, 1, 1, 1);

  // // --- LE SECRET EST ICI ---
  // // On crée une grille, mais on lui interdit de s'étendre.
  // // Elle va rester "groupée" au milieu du vert.
  // GtkWidget *grid = gtk_grid_new ();
  // gtk_widget_set_halign (grid, GTK_ALIGN_CENTER); // Centrage horizontal
  // gtk_widget_set_valign (grid, GTK_ALIGN_CENTER); // Centrage vertical
  // gtk_widget_set_hexpand (grid, FALSE);
  // gtk_widget_set_vexpand (grid, TRUE);

  // // On réduit l'espace pour que les mains soient proches du tapis
  // gtk_grid_set_row_spacing (GTK_GRID (grid), 10);
  // gtk_grid_set_column_spacing (GTK_GRID (grid), 10);

  // gtk_box_append (GTK_BOX (game_area), grid);

  // // // // 3. Le Carré de Jeu (Le Pli central)
  // GtkWidget *play_square = gtk_aspect_frame_new (0.5, 0.5, 1.0, FALSE);
  // gtk_widget_set_size_request (play_square, 350,
  //                              350); // Taille du carré central
  // gtk_widget_add_css_class (play_square, "play-area");
  // gtk_grid_attach (GTK_GRID (grid), play_square, 1, 1, 1, 1);

  // // 4. La Sidebar (Infos à droite)
  // GtkWidget *sidebar = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  // gtk_widget_set_hexpand (sidebar, TRUE);
  // gtk_widget_add_css_class (sidebar, "sidebar-style"); // Style blanc
  // gtk_box_append (GTK_BOX (main_layout), sidebar);

  // // 2. Création des zones (Placeholders pour les mains)
  // set_north_hand (grid);
  // set_west_hand (grid);
  // set_east_hand (grid);
  // set_south_hand (grid);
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