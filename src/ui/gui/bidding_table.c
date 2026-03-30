#include "ui/gui/bidding_table.h"

GtkWidget *
create_bidding_grid ()
{
  GtkWidget *grid = gtk_grid_new ();
  gtk_grid_set_column_spacing (GTK_GRID (grid), 5);
  gtk_grid_set_row_spacing (GTK_GRID (grid), 5);

  // Noms des colonnes (symboles ou texte)
  const char *columns[] = { S_CLUB, S_DIAMOND, S_HEART, S_SPADE, "NT" };

  for (int row = 1; row <= 7; row++)
    {
      // 1. Ajouter le chiffre de la ligne à gauche (1, 2, 3...)
      char label_str[2];
      sprintf (label_str, "%d", row);
      GtkWidget *bid_value = gtk_label_new (label_str);
      gtk_widget_add_css_class (bid_value, "bidding-text");
      gtk_grid_attach (GTK_GRID (grid), bid_value, 0, row - 1, 1, 1);

      for (int col = 0; col < 5; col++)
        {
          // 2. Créer le bouton d'enchère (ex: "1 ♥")
          GtkWidget *btn = gtk_button_new_with_label (columns[col]);

          // On peut ajouter une classe CSS pour le style "bouton de bridge"
          gtk_widget_add_css_class (btn, "bid-button");

          // Stocker les infos (Enchère : Niveau 'row' / Couleur 'col')
          // setup_bid_callback(btn, row, col);

          gtk_grid_attach (GTK_GRID (grid), btn, col + 1, row - 1, 1, 1);
        }
    }
  return grid;
}

GtkWidget *
create_bidding_table ()
{
  GtkWidget *bidding_table = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_add_css_class (bidding_table, "bidding-table");

  GtkWidget *label = gtk_label_new ("Bidding Table");
  gtk_widget_add_css_class (label, "bidding-text");
  gtk_box_append (GTK_BOX (bidding_table), label);

  GtkWidget *bidding_grid = create_bidding_grid ();
  gtk_box_append (GTK_BOX (bidding_table), bidding_grid);

  return bidding_table;
}

void
set_bidding_table (GtkWidget *overlay, game_t *game, config_info_t *config)
{
  (void)game;
  (void)config;

  printf ("CREATING BIDDING TABLE\n");

  GtkWidget *bidding_table = create_bidding_table ();

  gtk_overlay_add_overlay (GTK_OVERLAY (overlay), bidding_table);

  gtk_widget_set_halign (bidding_table, GTK_ALIGN_CENTER);
  gtk_widget_set_valign (bidding_table, GTK_ALIGN_CENTER);
}