#include "ui/gui/info_area.h"

void
set_info_panel (GtkWidget *layout, game_t *game)
{
  (void)game;
  GtkWidget *sidebar = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_size_request (sidebar, 300, -1); // Largeur fixe de 300px
  gtk_widget_add_css_class (sidebar, "sidebar-style");
  gtk_box_append (GTK_BOX (layout), sidebar);

  // Exemple : Ajouter un titre dans la sidebar
  GtkWidget *label = gtk_label_new ("Enchères / Scores");
  gtk_widget_set_margin_top (label, 20);
  gtk_box_append (GTK_BOX (sidebar), label);
}