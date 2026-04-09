#include <gtest/gtest.h>

#include <map>
#include <string>
#include <vector>

extern "C" {
#include "core/bidding.h"
#include "network/client.h"
#include "network/server.h"
#include "ui/cli/cli.h"
#include "ui/gui/gui.h"
#include "utils/utils.h"
}

// --- MOCK SYSTEM ---
static std::string last_sent_data;
static std::map<int, std::string> mock_recv_buffers;

extern "C" {
ssize_t send(int fd, const void *buf, size_t n, int flags) {
    (void)fd;
    (void)flags;
    last_sent_data.assign((const char *)buf, n);
    return n;
}
ssize_t recv(int fd, void *buf, size_t n, int flags) {
    (void)flags;
    if (mock_recv_buffers[fd].empty()) return 0;
    size_t len = std::min(n, mock_recv_buffers[fd].size());
    memcpy(buf, mock_recv_buffers[fd].c_str(), len);
    mock_recv_buffers[fd].erase(0, len);
    return len;
}
int close(int fd) {
    (void)fd;
    return 0;
}
int shutdown(int fd, int how) {
    (void)fd;
    (void)how;
    return 0;
}
}

class ServerTest : public ::testing::Test {
   protected:
    config_info_t config;
    bridge_table_t table;
    game_t game;

    void SetUp() override {
        memset(&config, 0, sizeof(config));
        memset(&table, 0, sizeof(table));
        memset(&game, 0, sizeof(game));
        table.game = &game;
        last_sent_data = "";
        for (int i = 0; i < 4; i++) table.player_fds[i] = 0;
    }
};

// Test de l'enregistrement des clients (register_new_client)
TEST_F(ServerTest, RegisterClients) {
    client_t clients[4];
    for (int i = 0; i < 4; i++) clients[i].ID = -1;
    struct sockaddr_in addr;

    register_new_client(clients, &addr, 10, 4, &config);
    EXPECT_EQ(clients[0].ID, 0);
    EXPECT_EQ(clients[0].FD, 10);

    register_new_client(clients, &addr, 11, 4, &config);
    EXPECT_EQ(clients[1].ID, 1);
    EXPECT_EQ(clients[1].FD, 11);
}

// Test du broadcast (table_broadcast)
TEST_F(ServerTest, TableBroadcast) {
    table.player_fds[0] = 10;
    table.player_fds[1] = 11;

    table_broadcast(&table, "HELLO\n", &config);
    EXPECT_EQ(last_sent_data, "HELLO\n");
}

// Test de la logique de jeu (process_bidding)
TEST_F(ServerTest, ProcessBiddingLogic) {
    game.phase = PHASE_BIDDING;
    table.player_fds[0] = 10;

    // Simuler une enchère valide (il faudrait mocker bidding_is_valid pour un
    // coverage total) Ici on teste si le message de broadcast est correctement
    // formé
    process_bidding(&table, 0, (char *)"BID_PASS", 0, 0, &config,
                    "UPDATE_BID_PASS 0 0 0\n");

    EXPECT_TRUE(last_sent_data.find("UPDATE_BID_PASS") != std::string::npos);
}

// Test de déconnexion
TEST_F(ServerTest, HandleDisconnect) {
    table.player_fds[0] = 20;  // another player to receive GAME_ABORT
    table.player_fds[1] = 30;
    table.player_fds[2] = 50;
    table.players_connected = 3;
    table.game_started = true;

    table_handle_disconnect(&table, 2, &config);

    EXPECT_EQ(table.player_fds[2], 0);
    EXPECT_EQ(table.players_connected, 2);
    EXPECT_FALSE(table.game_started);
    EXPECT_STREQ(last_sent_data.c_str(), "GAME_ABORT DISCONNECT\n");
}
