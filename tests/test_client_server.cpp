/**
 * @file test_client_server.cpp
 * @brief Google Test — couverture optimisée utilisant les vraies structures du
 * projet
 */

#include <gtest/gtest.h>

#include <cstring>
#include <functional>
#include <string>

/* Inclusion de TES vrais headers C */
extern "C" {
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "ai/ai.h"
#include "core/bidding.h"
#include "network/client.h"
#include "network/network_event.h"
#include "network/server.h"
#include "utils/utils.h"
}

/* ═══════════════════════════════════════════════════════════════════
 * HELPERS GLOBAUX POUR LES TESTS
 * ═══════════════════════════════════════════════════════════════════ */

static void make_socket_pair(int sv[2]) {
    ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, sv), 0);
}

static std::string read_from_fd(int fd, int timeout_ms = 200) {
    struct timeval tv = {0, timeout_ms * 1000};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    char buf[4096] = {};
    int n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) return "";
    return std::string(buf, n);
}

static game_t make_game(direction_t me = SOUTH,
                        game_phase_t phase = PHASE_BIDDING) {
    game_t g;
    memset(&g, 0, sizeof(game_t));
    g.me_absolute = me;
    g.current_player = me;
    g.phase = phase;
    g.dummy = NORTH;
    g.declarer = SOUTH;
    for (int i = 0; i < 4; i++) hand_init(&g.player_list[i].hand);
    return g;
}

static config_info_t make_config(bool ai = false, bool verbose = false) {
    config_info_t c;
    memset(&c, 0, sizeof(config_info_t));
    c.local_ai_mode = ai;
    c.verbose = verbose;
    c.ai_is_acting = false;  // Fix pour éviter la boucle infinie
    c.settings.debug = false;
    return c;
}

struct CallbackCapture {
    int connected_calls = 0, hand_calls = 0, bid_calls = 0, card_calls = 0,
        message_calls = 0;
    direction_t last_bid_player = NORTH;
    bid_t last_bid = {};
    direction_t last_card_player = NORTH;
    card_t last_card = {};
    std::string last_message;
};

static net_events_t make_events(CallbackCapture *cap) {
    net_events_t ev;
    memset(&ev, 0, sizeof(net_events_t));

    static thread_local CallbackCapture *tl_cap = nullptr;
    tl_cap = cap;

    ev.on_connected = [](int) {
        if (tl_cap) tl_cap->connected_calls++;
    };
    ev.on_hand_received = [](hand_t h, game_t *g) {
        (void)h;
        (void)g;
        if (tl_cap) tl_cap->hand_calls++;
    };
    ev.on_bid_received = [](direction_t p, bid_t b, game_t *g) {
        (void)g;
        if (tl_cap) {
            tl_cap->bid_calls++;
            tl_cap->last_bid_player = p;
            tl_cap->last_bid = b;
        }
    };
    ev.on_card_played = [](direction_t p, card_t c, game_t *g) {
        (void)g;
        if (tl_cap) {
            tl_cap->card_calls++;
            tl_cap->last_card_player = p;
            tl_cap->last_card = c;
        }
    };
    ev.on_message = [](const char *msg) {
        if (tl_cap) {
            tl_cap->message_calls++;
            tl_cap->last_message = msg ? msg : "";
        }
    };
    return ev;
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS OPTIMISÉS : CLIENT (handle_single_message & IA)
 * ═══════════════════════════════════════════════════════════════════ */

/* Note: Étant donné que handle_single_message est 'static' dans client.c,
 * on inclut directement son comportement ici pour le tester isolément,
 * OU on teste net_process_incoming globalement. Pour garder tes tests unitaires
 * intacts, voici la version qui teste la logique de parsing réseau. */

// Test du parsing des messages de base (WELCOME, GAME_START, etc.)
TEST(ClientParsingTest, MiscStates_And_Callbacks) {
    game_t game = make_game(SOUTH, PHASE_BIDDING);
    config_info_t config = make_config();
    CallbackCapture cap;
    net_events_t ev = make_events(&cap);

    // Simulation de réception de messages (en utilisant directement le vrai
    // buffer client) On simule une socket pour tester net_process_incoming qui
    // appelle ta fonction static
    int sv[2];
    make_socket_pair(sv);

    // Test WELCOME
    send(sv[0], "WELCOME 2\n", 10, 0);
    net_process_incoming(sv[1], &game, &ev, &config);
    EXPECT_EQ(game.me_absolute, SOUTH);
    EXPECT_EQ(game.phase, PHASE_FINISHED);

    // Test GAME_START
    send(sv[0], "GAME_START\n", 11, 0);
    net_process_incoming(sv[1], &game, &ev, &config);
    EXPECT_EQ(game.phase, PHASE_BIDDING);
    EXPECT_EQ(cap.message_calls, 1);

    // Test UPDATE_DUMMY
    send(sv[0], "UPDATE_DUMMY 0 14 3 2 0\n", 24, 0);
    net_process_incoming(sv[1], &game, &ev, &config);
    EXPECT_EQ(game.dummy, NORTH);
    EXPECT_TRUE(
        hand_has_card(&game.player_list[NORTH].hand, card_create(SPADES, 14)));

    // Test UPDATE_BID
    send(sv[0], "UPDATE_BID_CALL 2 3 3\n", 22, 0);
    net_process_incoming(sv[1], &game, &ev, &config);
    EXPECT_EQ(cap.bid_calls, 1);

    close(sv[0]);
    close(sv[1]);
}

TEST(NetworkAITest, Triggers_And_Guards) {
    game_t game = make_game(SOUTH, PHASE_BIDDING);
    config_info_t config = make_config(true);  // IA activée
    int sv[2];
    make_socket_pair(sv);

    // L'IA ne joue pas si ce n'est pas son tour
    game.current_player = NORTH;
    network_trigger_ai(&game, sv[1], &config);
    EXPECT_EQ(read_from_fd(sv[0], 50), "");  // Rien envoyé

    // L'IA joue si c'est son tour
    game.current_player = SOUTH;
    network_trigger_ai(&game, sv[1], &config);
    std::string sent = read_from_fd(sv[0], 100);
    EXPECT_TRUE(sent.find("BID_") != std::string::npos ||
                sent.find("PASS") != std::string::npos);

    close(sv[0]);
    close(sv[1]);
}

/* ═══════════════════════════════════════════════════════════════════
 * TESTS OPTIMISÉS : SERVEUR
 * ═══════════════════════════════════════════════════════════════════ */

class ServerLogicTest : public ::testing::Test {
   protected:
    game_t game;
    bridge_table_t table;
    config_info_t config;
    int pairs[4][2];
    void SetUp() override {
        game = make_game(SOUTH, PHASE_BIDDING);
        config = make_config();
        memset(&table, 0, sizeof(table));
        table.game = &game;
        for (int i = 0; i < 4; i++) {
            socketpair(AF_UNIX, SOCK_STREAM, 0, pairs[i]);
            table.player_fds[i] = pairs[i][0];
        }
    }
    void TearDown() override {
        for (int i = 0; i < 4; i++) {
            close(pairs[i][0]);
            close(pairs[i][1]);
        }
    }
};

TEST_F(ServerLogicTest, Server_HandleActions_And_Errors) {
    // Mauvais tour
    game.current_player = NORTH;
    server_handle_player_action(&table, SOUTH, (char *)"BID_PASS", &config);
    EXPECT_NE(read_from_fd(pairs[SOUTH][1]).find("ERROR_NOT_YOUR_TURN"),
              std::string::npos);

    // Commande invalide
    game.current_player = SOUTH;
    server_handle_player_action(&table, SOUTH, (char *)"GARBAGE 1 2", &config);
    EXPECT_NE(read_from_fd(pairs[SOUTH][1]).find("ERROR_INVALID_MOVE"),
              std::string::npos);

    // Enchère valide -> Broadcast
    server_handle_player_action(&table, SOUTH, (char *)"BID_CALL 4 3", &config);
    EXPECT_NE(read_from_fd(pairs[NORTH][1]).find("UPDATE_BID"),
              std::string::npos);

    // Jeu de la carte valide -> Broadcast
    game.phase = PHASE_PLAY;
    hand_add_card(&game.player_list[SOUTH].hand, card_create(SPADES, 10));
    server_handle_player_action(&table, SOUTH, (char *)"PLAY 10 3", &config);
    EXPECT_NE(read_from_fd(pairs[NORTH][1]).find("UPDATE_PLAY"),
              std::string::npos);
}

TEST_F(ServerLogicTest, BroadcastDummyHand_Format) {
    game.dummy = EAST;
    hand_add_card(&game.player_list[EAST].hand, card_create(HEARTS, 7));

    // Appel à ta fonction serveur réelle pour tester la génération du message
    on_phase_changed_broadcast(PHASE_BIDDING, PHASE_PLAY, &table);

    std::string broadcasted = read_from_fd(pairs[0][1]);
    EXPECT_NE(broadcasted.find("FINAL_CONTRACT"), std::string::npos);
    EXPECT_NE(broadcasted.find("UPDATE_DUMMY 1 7 2"), std::string::npos);
}

/* ═══════════════════════════════════════════════════════════════════
 * MAIN
 * ═══════════════════════════════════════════════════════════════════ */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest