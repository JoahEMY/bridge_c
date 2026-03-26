#include "ui/gui/game_area.h"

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
          gtk_widget_set_margin_top (card, -120);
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
          gtk_widget_set_margin_top (card, -120);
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

      gtk_widget_add_css_class (card, "card-anim");

      gtk_box_append (GTK_BOX (south_hand), card);
    }

  gtk_grid_attach (GTK_GRID (grid), south_hand, 1, 2, 1, 1);
}

void
set_game_area (GtkWidget *layout)
{
  GtkWidget *game_area = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (game_area, "game-area"); // Le fond vert
  gtk_widget_set_hexpand (game_area,
                          TRUE); // Elle prend toute la place restante
  gtk_box_append (GTK_BOX (layout), game_area);

  // On remet ta grille au milieu de la zone de jeu
  GtkWidget *grid = gtk_grid_new ();
  gtk_widget_set_halign (grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (grid, GTK_ALIGN_CENTER);
  gtk_box_append (GTK_BOX (game_area), grid);

  GtkWidget *center_pile = gtk_grid_new ();
  gtk_widget_add_css_class (center_pile, "center-pile");
  gtk_widget_set_margin_start (center_pile, 60);
  gtk_widget_set_margin_top (center_pile, 60);
  gtk_widget_set_margin_end (center_pile, 60);
  gtk_widget_set_margin_bottom (center_pile, 60);
  gtk_grid_attach (GTK_GRID (grid), center_pile, 1, 1, 1, 1);

  // Création des zones (Placeholders pour les mains)
  set_north_hand (grid);
  set_west_hand (grid);
  set_east_hand (grid);
  set_south_hand (grid);
}