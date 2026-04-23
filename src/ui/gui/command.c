// ui/gui/command.c
#include "ui/gui/command.h"
#include "core/save.h"
#include "ui/gui/bidding_table.h"

// Gardez vos structures ShortcutData et FileDialogData...
typedef struct
{
  game_t *game;
  config_info_t *config;
  GtkWidget *window;
} ShortcutData;

typedef enum
{
  ACTION_SAVE,
  ACTION_LOAD
} file_action_t;

typedef struct
{
  ShortcutData *sd;
  file_action_t action;
} FileDialogData;

/**
 * @brief Resets the game state while maintaining the same memory address for
 * UI consistency.
 */
void
game_reset (game_t *game, config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Resetting game state to initial bidding phase...\n");

  /* Reset main game logic counters and phases */
  set_game_phase (game, PHASE_BIDDING);
  game->current_player = game->dealer;
  game->bid_count = 0;
  game->played_trick_count = 0;
  free_undo (game);
  free_redo (game);

  /* Re-initialize player hands and trick scores */
  for (int i = 0; i < 4; i++)
    {
      hand_init (&game->player_list[i].hand);
      game->player_list[i].tricks_won = 0;
    }

  if (config->settings.debug)
    g_print ("[DEBUG] Game reset complete: Phase = %d, Dealer = %d\n",
             game->phase, game->dealer);
}

/**
 * @brief Callback for file dialog responses (Load/Save).
 * Handles file path retrieval and triggers UI refreshes on success.
 */
void
on_file_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  FileDialogData *fdd = (FileDialogData *)user_data;
  GFile *file;
  GError *error = NULL;

  /* Retrieve the file handle from the async operation */
  if (fdd->action == ACTION_SAVE)
    file = gtk_file_dialog_save_finish (dialog, res, &error);
  else
    file = gtk_file_dialog_open_finish (dialog, res, &error);

  if (error)
    {
      g_warning ("[DEBUG] File dialog error: %s", error->message);
      g_error_free (error);
    }
  else if (file)
    {
      char *path = g_file_get_path (file);

      if (fdd->action == ACTION_SAVE)
        {
          if (save_to_file (fdd->sd->game, path))
            if (fdd->sd->config->verbose)
              g_print ("[INFO] Game successfully saved to: %s\n", path);
        }
      else
        {
          if (load_from_file (fdd->sd->game, path))
            {
              if (fdd->sd->config->verbose)
                g_print ("[INFO] Game successfully loaded from: %s\n", path);
              /* Sync the UI with the newly loaded data */
              g_signal_emit_by_name (g_application_get_default (), "bid-made");
              g_signal_emit_by_name (g_application_get_default (),
                                     SIGNAL_CARD_PLAYED);
            }
        }

      g_free (path);
      g_object_unref (file);
    }

  g_free (fdd); /* Cleanup task-specific data */
}

/**
 * @brief Instantiates a modern GTK4 file dialog for IO operations.
 */
void
launch_file_dialog (GtkWidget *parent, ShortcutData *sd, file_action_t action)
{
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  FileDialogData *fdd = g_new0 (FileDialogData, 1);
  fdd->sd = sd;
  fdd->action = action;

  if (action == ACTION_SAVE)
    {
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Launching Save dialog...\n");
      gtk_file_dialog_set_title (dialog, "Save Bridge Game");
      gtk_file_dialog_save (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
  else
    {
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Launching Load dialog...\n");
      gtk_file_dialog_set_title (dialog, "Load Bridge Game");
      gtk_file_dialog_open (dialog, GTK_WINDOW (parent), NULL,
                            on_file_dialog_response, fdd);
    }
}

/**
 * @brief Handles the user's choice from the exit confirmation alert.
 */
void
on_quit_dialog_response (GObject *source_object, GAsyncResult *res,
                         gpointer user_data)
{
  GtkAlertDialog *dialog = GTK_ALERT_DIALOG (source_object);
  int response = gtk_alert_dialog_choose_finish (dialog, res, NULL);
  ShortcutData *sd = (ShortcutData *)user_data;

  switch (response)
    {
    case 0: /* Save choice */
      if (sd->config->verbose)
        g_print ("[INFO] User chose to save before quitting.\n");
      launch_file_dialog (GTK_WIDGET (sd->window), sd, ACTION_SAVE);
      break;

    case 1: /* Quit anyway */
      if (sd->config->verbose)
        g_print ("[INFO] Quitting without saving...\n");
      g_application_quit (G_APPLICATION (g_application_get_default ()));
      break;

    default: /* Cancel/Dismiss */
      if (sd->config->settings.debug)
        g_print ("[DEBUG] Quit aborted by user.\n");
      break;
    }
}

/* ============================================================
 * Callbacks d'actions spécifiques
 * ============================================================ */

static void
action_new_game (GSimpleAction *action, GVariant *parameter,
                 gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  game_reset (sd->game, sd->config);
  game_deal (sd->game);

  g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
  g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);

  if (sd->config->verbose)
    g_print ("[INFO] Starting a fresh game. UI updated.\n");
}

static void
action_save_game (GSimpleAction *action, GVariant *parameter,
                  gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  launch_file_dialog (sd->window, sd, ACTION_SAVE);
}

static void
action_load_game (GSimpleAction *action, GVariant *parameter,
                  gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  launch_file_dialog (sd->window, sd, ACTION_LOAD);
}

static void
action_undo (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  if (game_undo (sd->game))
    {
      if (sd->config->verbose)
        g_print ("[INFO] Undo successful.\n");
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
}

static void
action_redo (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  if (game_redo (sd->game))
    {
      if (sd->config->verbose)
        g_print ("[INFO] Redo successful.\n");
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_CARD_PLAYED);
      g_signal_emit_by_name (g_application_get_default (), SIGNAL_BID_MADE);
    }
}

static void
action_quit (GSimpleAction *action, GVariant *parameter, gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  GtkAlertDialog *alert
      = gtk_alert_dialog_new ("Do you want to save before quitting?");
  const char *buttons[] = { "Save", "Quit without saving", "Cancel", NULL };

  gtk_alert_dialog_set_buttons (alert, buttons);
  gtk_alert_dialog_set_default_button (alert, 0);
  gtk_alert_dialog_set_cancel_button (alert, 2);

  gtk_alert_dialog_choose (alert, GTK_WINDOW (sd->window), NULL,
                           on_quit_dialog_response, sd);
}

/* ============================================================
 * Configuration Dialog (Interactive)
 * ============================================================ */

// Structure pour garder une trace des widgets de saisie
typedef struct
{
  ShortcutData *sd;
  GtkWidget *dialog;

  // Session
  GtkWidget *chk_verbose;
  GtkWidget *chk_debug;
  GtkWidget *chk_open_game;
  GtkWidget *spin_max_games;

  // Game settings
  GtkWidget *spin_seed;
  GtkWidget *spin_ai_time;
  GtkWidget *drop_ai_mode;
  GtkWidget *spin_ai_depth;
  GtkWidget *spin_ai_pimc;

  // AI Players
  GtkWidget *chk_ai[4];
} ConfigDialogData;

// Libération de la mémoire quand la fenêtre est détruite
static void
on_config_dialog_destroy (GtkWidget *widget, gpointer user_data)
{
  (void)widget;
  g_free (user_data);
}

// Action du bouton "Cancel"
static void
on_config_cancel (GtkButton *btn, gpointer user_data)
{
  (void)btn;
  ConfigDialogData *data = (ConfigDialogData *)user_data;
  gtk_window_destroy (GTK_WINDOW (data->dialog));
}

// Action du bouton "Save"
static void
on_config_save (GtkButton *btn, gpointer user_data)
{
  (void)btn;
  ConfigDialogData *data = (ConfigDialogData *)user_data;
  config_info_t *config = data->sd->config;
  game_t *game = data->sd->game;

  // Mise à jour de la configuration de Session
  config->verbose
      = gtk_check_button_get_active (GTK_CHECK_BUTTON (data->chk_verbose));
  config->settings.debug
      = gtk_check_button_get_active (GTK_CHECK_BUTTON (data->chk_debug));
  config->open_game
      = gtk_check_button_get_active (GTK_CHECK_BUTTON (data->chk_open_game));
  config->max_games = gtk_spin_button_get_value_as_int (
      GTK_SPIN_BUTTON (data->spin_max_games));

  // Mise à jour des paramètres de la partie (si elle existe)
  if (game != NULL)
    {
      game->settings.random_seed = gtk_spin_button_get_value_as_int (
          GTK_SPIN_BUTTON (data->spin_seed));
      game->settings.ai_time = gtk_spin_button_get_value_as_int (
          GTK_SPIN_BUTTON (data->spin_ai_time));
      game->settings.ai_expecti_depth = gtk_spin_button_get_value_as_int (
          GTK_SPIN_BUTTON (data->spin_ai_depth));
      game->settings.ai_pimc_samples = gtk_spin_button_get_value_as_int (
          GTK_SPIN_BUTTON (data->spin_ai_pimc));

      int mode_idx
          = gtk_drop_down_get_selected (GTK_DROP_DOWN (data->drop_ai_mode));
      if (mode_idx == AI_EXPECTIMINIMAX)
        game->settings.ai_mode = AI_EXPECTIMINIMAX;
      else if (mode_idx == AI_PIMC)
        game->settings.ai_mode = AI_PIMC;
      else
        game->settings.ai_mode = AI_RANDOM;

      // Mise à jour de l'IA pour les joueurs
      for (int i = 0; i < 4; i++)
        {
          game->player_list[i].is_ai = gtk_check_button_get_active (
              GTK_CHECK_BUTTON (data->chk_ai[i]));
        }
    }

  if (config->verbose)
    g_print ("[INFO] Configuration mise à jour depuis l'interface GUI.\n");

  gtk_window_destroy (GTK_WINDOW (data->dialog));
}

static void
action_show_config (GSimpleAction *action, GVariant *parameter,
                    gpointer user_data)
{
  (void)action;
  (void)parameter;
  ShortcutData *sd = (ShortcutData *)user_data;
  config_info_t *config = sd->config;
  game_t *game = sd->game;

  if (config && config->settings.debug)
    g_print ("[DEBUG] Executing interactive action_show_config (GUI)\n");

  ConfigDialogData *cdata = g_new0 (ConfigDialogData, 1);
  cdata->sd = sd;

  // 1. Création de la fenêtre de dialogue
  GtkWidget *dialog = gtk_window_new ();
  cdata->dialog = dialog;
  gtk_window_set_title (GTK_WINDOW (dialog), "Configuration");
  gtk_window_set_transient_for (GTK_WINDOW (dialog), GTK_WINDOW (sd->window));
  gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
  gtk_window_set_default_size (GTK_WINDOW (dialog), 400, 500);

  // Nettoyage automatique de la structure à la fermeture
  g_signal_connect (dialog, "destroy", G_CALLBACK (on_config_dialog_destroy),
                    cdata);

  // Conteneur principal + Scroll (utile si la config devient grande)
  GtkWidget *scroll = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroll),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_window_set_child (GTK_WINDOW (dialog), scroll);

  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 15);
  gtk_widget_set_margin_start (box, 20);
  gtk_widget_set_margin_end (box, 20);
  gtk_widget_set_margin_top (box, 20);
  gtk_widget_set_margin_bottom (box, 20);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroll), box);

  GtkWidget *grid = gtk_grid_new ();
  gtk_grid_set_row_spacing (GTK_GRID (grid), 10);
  gtk_grid_set_column_spacing (GTK_GRID (grid), 30);
  gtk_box_append (GTK_BOX (box), grid);

  int row = 0;

// Helper macro pour ajouter une ligne avec un libellé et un widget
#define ADD_WIDGET_ROW(title_text, widget)                                    \
  do                                                                          \
    {                                                                         \
      GtkWidget *lbl = gtk_label_new (title_text);                            \
      gtk_widget_set_halign (lbl, GTK_ALIGN_START);                           \
      gtk_widget_set_valign (widget, GTK_ALIGN_CENTER);                       \
      gtk_grid_attach (GTK_GRID (grid), lbl, 0, row, 1, 1);                   \
      gtk_grid_attach (GTK_GRID (grid), widget, 1, row, 1, 1);                \
      row++;                                                                  \
    }                                                                         \
  while (0)

#define ADD_SECTION(title)                                                    \
  do                                                                          \
    {                                                                         \
      GtkWidget *lbl = gtk_label_new (NULL);                                  \
      char *markup = g_strdup_printf (                                        \
          "<span weight='bold' size='large'>%s</span>", title);               \
      gtk_label_set_markup (GTK_LABEL (lbl), markup);                         \
      gtk_widget_set_halign (lbl, GTK_ALIGN_START);                           \
      gtk_widget_set_margin_top (lbl, (row == 0) ? 0 : 15);                   \
      gtk_widget_set_margin_bottom (lbl, 5);                                  \
      gtk_grid_attach (GTK_GRID (grid), lbl, 0, row, 2, 1);                   \
      g_free (markup);                                                        \
      row++;                                                                  \
    }                                                                         \
  while (0)

  // --- Session ---
  ADD_SECTION ("=== Session ===");

  cdata->chk_verbose = gtk_check_button_new ();
  gtk_check_button_set_active (GTK_CHECK_BUTTON (cdata->chk_verbose),
                               config->verbose);
  ADD_WIDGET_ROW ("verbose", cdata->chk_verbose);

  cdata->chk_debug = gtk_check_button_new ();
  gtk_check_button_set_active (GTK_CHECK_BUTTON (cdata->chk_debug),
                               config->settings.debug);
  ADD_WIDGET_ROW ("debug", cdata->chk_debug);

  cdata->chk_open_game = gtk_check_button_new ();
  gtk_check_button_set_active (GTK_CHECK_BUTTON (cdata->chk_open_game),
                               config->open_game);
  ADD_WIDGET_ROW ("open-game", cdata->chk_open_game);

  cdata->spin_max_games = gtk_spin_button_new_with_range (1, 1000, 1);
  gtk_spin_button_set_value (GTK_SPIN_BUTTON (cdata->spin_max_games),
                             config->max_games);
  ADD_WIDGET_ROW ("max-games", cdata->spin_max_games);

  // --- Game Settings ---
  if (game != NULL)
    {
      ADD_SECTION ("=== Game settings ===");

      cdata->spin_seed = gtk_spin_button_new_with_range (0, G_MAXUINT, 1);
      gtk_spin_button_set_value (GTK_SPIN_BUTTON (cdata->spin_seed),
                                 game->settings.random_seed);
      ADD_WIDGET_ROW ("seed", cdata->spin_seed);

      cdata->spin_ai_time = gtk_spin_button_new_with_range (1, 60000, 100);
      gtk_spin_button_set_value (GTK_SPIN_BUTTON (cdata->spin_ai_time),
                                 game->settings.ai_time);
      ADD_WIDGET_ROW ("ai-time (ms)", cdata->spin_ai_time);

      // Dropdown for AI Mode
      const char *modes[] = { "random", "expectiminimax", "pimc", NULL };
      cdata->drop_ai_mode = gtk_drop_down_new_from_strings (modes);
      int default_mode_idx = game->settings.ai_mode;
      gtk_drop_down_set_selected (GTK_DROP_DOWN (cdata->drop_ai_mode),
                                  default_mode_idx);
      ADD_WIDGET_ROW ("ai-mode", cdata->drop_ai_mode);

      cdata->spin_ai_depth = gtk_spin_button_new_with_range (1, 20, 1);
      gtk_spin_button_set_value (GTK_SPIN_BUTTON (cdata->spin_ai_depth),
                                 game->settings.ai_expecti_depth);
      ADD_WIDGET_ROW ("ai-expecti-depth", cdata->spin_ai_depth);

      cdata->spin_ai_pimc = gtk_spin_button_new_with_range (1, 10000, 10);
      gtk_spin_button_set_value (GTK_SPIN_BUTTON (cdata->spin_ai_pimc),
                                 game->settings.ai_pimc_samples);
      ADD_WIDGET_ROW ("ai-pimc-samples", cdata->spin_ai_pimc);

      // --- AI Players ---
      ADD_SECTION ("=== AI players ===");
      for (int i = 0; i < 4; i++)
        {
          cdata->chk_ai[i] = gtk_check_button_new_with_label ("Is AI");
          gtk_check_button_set_active (GTK_CHECK_BUTTON (cdata->chk_ai[i]),
                                       game->player_list[i].is_ai);
          ADD_WIDGET_ROW (direction_to_string ((direction_t)i),
                          cdata->chk_ai[i]);
        }
    }
  else
    {
      ADD_SECTION ("(no active game)");
    }

#undef ADD_WIDGET_ROW
#undef ADD_SECTION

  // --- Boutons Save / Cancel ---
  GtkWidget *btn_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_widget_set_halign (btn_box, GTK_ALIGN_END);
  gtk_widget_set_margin_top (btn_box, 20);

  GtkWidget *btn_cancel = gtk_button_new_with_label ("Cancel");
  GtkWidget *btn_save = gtk_button_new_with_label ("Save");
  gtk_widget_add_css_class (btn_save,
                            "suggested-action"); // Style bleu GTK par défaut

  g_signal_connect (btn_cancel, "clicked", G_CALLBACK (on_config_cancel),
                    cdata);
  g_signal_connect (btn_save, "clicked", G_CALLBACK (on_config_save), cdata);

  gtk_box_append (GTK_BOX (btn_box), btn_cancel);
  gtk_box_append (GTK_BOX (btn_box), btn_save);

  // Ajout de la boite de boutons à la fin (en dehors de la grille)
  gtk_box_append (GTK_BOX (box), btn_box);

  // Affichage de la fenêtre
  gtk_window_present (GTK_WINDOW (dialog));
}

/* ============================================================
 * Configuration des Actions pour GTK4
 * ============================================================ */

void
setup_window_actions (GtkApplicationWindow *window, game_t *game,
                      config_info_t *config)
{
  if (config->verbose)
    g_print ("[INFO] Setting up Actions & Keyboard shortcuts...\n");

  ShortcutData *sd = g_new0 (ShortcutData, 1);
  sd->game = game;
  sd->config = config;
  sd->window = GTK_WIDGET (window);

  struct
  {
    const char *name;
    void (*callback) (GSimpleAction *, GVariant *, gpointer);
    const char *accel;
  } actions[] = { { "new_game", action_new_game, "<Control>n" },
                  { "load_game", action_load_game, "<Control>l" },
                  { "save_game", action_save_game, "<Control>s" },
                  { "undo", action_undo, "<Control>u" },
                  { "redo", action_redo, "<Control>r" },
                  { "quit", action_quit, "<Control>q" },
                  { "show_config", action_show_config, "<Control>comma" } };

  GtkApplication *app = gtk_window_get_application (GTK_WINDOW (window));

  for (size_t i = 0; i < G_N_ELEMENTS (actions); i++)
    {
      // 1. Création de l'action simple (sans paramètre d'état)
      GSimpleAction *action = g_simple_action_new (actions[i].name, NULL);
      g_signal_connect (action, "activate", G_CALLBACK (actions[i].callback),
                        sd);

      // 2. Ajout de l'action à la fenêtre (préfixe implicite "win.")
      g_action_map_add_action (G_ACTION_MAP (window), G_ACTION (action));

      // 3. Liaison de l'action avec un raccourci clavier au niveau de
      // l'application
      if (actions[i].accel)
        {
          const char *accels[] = { actions[i].accel, NULL };
          char *action_id = g_strdup_printf ("win.%s", actions[i].name);
          gtk_application_set_accels_for_action (app, action_id, accels);
          g_free (action_id);
        }

      g_object_unref (action); // GActionMap en prend possession
    }
}