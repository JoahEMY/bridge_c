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
                  { "quit", action_quit, "<Control>q" } };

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