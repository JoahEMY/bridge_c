/**
 * @file test_gui_main.cpp
 * @brief Extension tests for gui.c and window.c
 */

#include <gtest/gtest.h>

extern "C" {
#include "core/game.h"
#include "ui/gui/gui.h"
#include "ui/gui/window.h"
#include "utils/utils.h"
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : gui.c (Signal Registration)
 * ═══════════════════════════════════════════════════════════════════ */

TEST(GuiTest, SignalsAreRegistered) {
    // Call the function that creates custom GSignals
    create_signals();

    // Verify "bid-made" is registered in the GObject signal system
    guint signal_id = g_signal_lookup("bid-made", GTK_TYPE_APPLICATION);
    EXPECT_NE(signal_id, 0)
        << "Signal 'bid-made' was not registered correctly.";

    // Verify SIGNAL_CARD_PLAYED is registered
    // Note: SIGNAL_CARD_PLAYED is usually a macro defined in your headers
    guint card_signal_id =
        g_signal_lookup(SIGNAL_CARD_PLAYED, GTK_TYPE_APPLICATION);
    EXPECT_NE(card_signal_id, 0)
        << "Signal for card played was not registered correctly.";
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS : window.c (Main Layout Construction)
 * ═══════════════════════════════════════════════════════════════════ */

class WindowTest : public ::testing::Test {
   protected:
    game_t game;
    config_info_t config;

    void SetUp() override {
        memset(&game, 0, sizeof(game_t));
        memset(&config, 0, sizeof(config_info_t));
        // Minimal card setup to avoid crashes during hand rendering
        for (int i = 0; i < 4; i++) hand_init(&game.player_list[i].hand);
    }
};

TEST_F(WindowTest, ApplyStyleDoesNotCrash) {
    // Testing CSS loading is hard without a display, but we ensure
    // the function logic handles the provider creation without crashing.
    // If the .css file is missing, GTK usually logs a warning but doesn't
    // abort.
    EXPECT_NO_THROW(apply_global_table_style());
}

TEST_F(WindowTest, SetGameGridCreatesHierarchy) {
    // Create a dummy window (GTK must be initialized in main)
    GtkWidget* window = gtk_window_new();

    // Build the UI inside the window
    set_game_grid(GTK_WINDOW(window), &game, &config);

    // 1. Check if the window has a child
    GtkWidget* main_layout = gtk_window_get_child(GTK_WINDOW(window));
    ASSERT_NE(main_layout, nullptr);
    EXPECT_TRUE(GTK_IS_BOX(main_layout));

    // 2. Check if it's a horizontal box (as per window.c logic)
    EXPECT_EQ(gtk_orientable_get_orientation(GTK_ORIENTABLE(main_layout)),
              GTK_ORIENTATION_HORIZONTAL);

    // 3. Verify it contains exactly two main areas: Game Area and Info Panel
    int child_count = 0;
    for (GtkWidget* child = gtk_widget_get_first_child(main_layout);
         child != NULL; child = gtk_widget_get_next_sibling(child)) {
        child_count++;
    }
    EXPECT_EQ(child_count, 2);

    gtk_window_destroy(GTK_WINDOW(window));
}

TEST_F(WindowTest, ActivateFunctionInitialization) {
    // We simulate the 'activate' callback behavior
    GtkApplication* app =
        gtk_application_new("com.test.bridge", G_APPLICATION_DEFAULT_FLAGS);

    // In window.c, activate expects activate_data_t
    struct {
        game_t* game;
        config_info_t* config;
    } test_data = {&game, &config};

    // We don't call g_application_run (it would block),
    // but we manually call the activate function to check for early segfaults.
    // Note: Depending on your environment, gtk_window_maximize might need a
    // real X11/Wayland display.
    if (gdk_display_get_default() != NULL) {
        EXPECT_NO_THROW(activate(app, &test_data));
    }

    g_object_unref(app);
}

/* ═══════════════════════════════════════════════════════════════════
 * MAIN ENTRY POINT
 * ═══════════════════════════════════════════════════════════════════ */

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);

    // Initializing GTK is mandatory for any widget/signal tests
    // Using X11/Cairo backend env vars (already in your gui.c)
    // helps stability in headless CI environments.
    g_setenv("GDK_BACKEND", "x11", 0);
    gtk_init();

    return RUN_ALL_TESTS();
}