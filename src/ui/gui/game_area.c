#include "ui/gui/game_area.h"

void
clear_container (GtkWidget *container)
{
  GtkWidget *child;
  // On récupère le premier enfant, et tant qu'il y en a un, on le supprime
  while ((child = gtk_widget_get_first_child (container)) != NULL)
    {
      // Si c'est une Box
      if (GTK_IS_BOX (container))
        {
          gtk_box_remove (GTK_BOX (container), child);
        }
      // Si c'est une Grid
      else if (GTK_IS_GRID (container))
        {
          gtk_grid_remove (GTK_GRID (container), child);
        }
    }
}

void
update_game_display (GtkWidget *grid, game_t *game)
{
  clear_container (grid);
  set_fold_area (grid, game);
  set_north_hand (grid, game);
  set_west_hand (grid, game);
  set_east_hand (grid, game);
  set_south_hand (grid, game);
}

void
on_card_pressed (GtkGestureClick *gesture, int n_press, double x, double y,
                 gpointer card_data)
{
  (void)gesture;
  (void)n_press;
  (void)x;
  (void)y;
  card_data_t *data = (card_data_t *)card_data;

  g_print ("Clic détecté ! Carte jouée : %s of %s\n",
           value_to_string (data->card_played.value),
           get_suit_full_name (data->card_played.color));

  if (!game_play_card (data->game, SOUTH, data->card_played))
    {
      fprintf (stderr, "ERROR : failed to play card\n");
    }
  else
    {
      update_game_display (data->grid, data->game);
    }
}

void
set_north_hand (GtkWidget *grid, game_t *game)
{
  GtkWidget *north_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_margin_start (north_hand, 65);
  gtk_widget_set_valign (north_hand, GTK_ALIGN_END); // Collé au tapis

  hand_t hand = game->player_list[NORTH].hand;

  for (int i = 0; i < hand_count (&hand); i++)
    {
      GtkWidget *card = create_card_from_png ("", "Back");
      gtk_widget_set_margin_start (card, -65);
      gtk_box_append (GTK_BOX (north_hand), card);
    }
  gtk_grid_attach (GTK_GRID (grid), north_hand, 1, 0, 1, 1);
}

void
set_east_hand (GtkWidget *grid, game_t *game)
{
  GtkWidget *east_hand = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign (east_hand, GTK_ALIGN_START);

  hand_t hand = game->player_list[EAST].hand;

  for (int i = 0; i < hand_count (&hand); i++)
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
set_west_hand (GtkWidget *grid, game_t *game)
{
  GtkWidget *west_hand = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_halign (west_hand,
                         GTK_ALIGN_END); // Collé au bord gauche du tapis

  hand_t hand = game->player_list[WEST].hand;

  for (int i = 0; i < hand_count (&hand); i++)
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
set_south_hand (GtkWidget *grid, game_t *game)
{
  GtkWidget *south_hand = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_margin_start (south_hand, 65);
  gtk_widget_set_halign (south_hand, GTK_ALIGN_CENTER);
  gtk_widget_set_margin_bottom (south_hand, 20);

  hand_t hand = game->player_list[SOUTH].hand;
  card_t *card_list = get_card_list_from_hand (hand);

  for (int i = 0; i < hand_count (&hand); i++)
    {
      color_t suit = card_list[i].color;
      value_t value = card_list[i].value;
      GtkWidget *card = create_card_from_png (get_suit_full_name (suit),
                                              value_to_string (value));

      gtk_widget_set_margin_start (card, -65);

      gtk_widget_add_css_class (card, "card-anim");

      GtkGesture *gesture = gtk_gesture_click_new ();
      gtk_widget_add_controller (card, GTK_EVENT_CONTROLLER (gesture));

      card_data_t *card_data = g_new0 (card_data_t, 1);
      card_data->game = game;
      card_data->card_played = card_list[i];
      card_data->grid = grid;

      g_signal_connect (gesture, "pressed", G_CALLBACK (on_card_pressed),
                        card_data);

      g_object_set_data_full (G_OBJECT (gesture), "card-data", card_data,
                              g_free);
      gtk_box_append (GTK_BOX (south_hand), card);
    }

  free (card_list);
  gtk_grid_attach (GTK_GRID (grid), south_hand, 1, 2, 1, 1);
}

void
set_fold_area (GtkWidget *grid, game_t *game)
{
  (void)game;
  GtkWidget *center_pile = gtk_grid_new ();
  gtk_widget_add_css_class (center_pile, "center-pile");
  gtk_widget_set_margin_start (center_pile, 60);
  gtk_widget_set_margin_top (center_pile, 60);
  gtk_widget_set_margin_end (center_pile, 60);
  gtk_widget_set_margin_bottom (center_pile, 60);
  gtk_grid_attach (GTK_GRID (grid), center_pile, 1, 1, 1, 1);

  for (int i = NORTH; i <= WEST; i++)
    {
      GtkWidget *card_slot;
      if (i == NORTH || i == SOUTH)
        {
          card_slot = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
        }
      else
        {
          card_slot = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
        }
      gtk_widget_set_halign (card_slot, GTK_ALIGN_CENTER);

      int col[] = { 1, 2, 1, 0 };
      int row[] = { 0, 1, 2, 1 };

      color_t suit = game->current_trick.cards[i].color;
      value_t value = game->current_trick.cards[i].value;
      GtkWidget *card = create_card_from_png (get_suit_full_name (suit),
                                              value_to_string (value));

      gtk_box_append (GTK_BOX (card_slot), card);

      gtk_grid_attach (GTK_GRID (center_pile), card_slot, col[i], row[i], 1,
                       1);
    }
}

void
set_game_area (GtkWidget *layout, game_t *game)
{
  GtkWidget *game_area = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (game_area, "game-area"); // Le fond vert
  gtk_widget_set_hexpand (game_area,
                          TRUE); // Elle prend toute la place restante
  gtk_box_append (GTK_BOX (layout), game_area);

  game->phase = PHASE_PLAY;
  game->current_player = SOUTH;

  // On remet ta grille au milieu de la zone de jeu
  GtkWidget *grid = gtk_grid_new ();
  gtk_widget_set_halign (grid, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (grid, GTK_ALIGN_CENTER);
  gtk_box_append (GTK_BOX (game_area), grid);

  // Création des zones (Placeholders pour les mains)
  update_game_display (grid, game);
}