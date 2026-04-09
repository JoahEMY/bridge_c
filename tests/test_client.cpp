#include <gtest/gtest.h>

#include <map>
#include <string>
#include <vector>

extern "C" {
#include "network/client.h"
#include "network/server.h"
// On déclare les structures internes si elles ne sont pas dans les .h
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

class ClientTest : public ::testing::Test {
   protected:
    game_t game;
    net_events_t events;
    config_info_t config;

    void SetUp() override {
        memset(&game, 0, sizeof(game));
        memset(&events, 0, sizeof(events));
        memset(&config, 0, sizeof(config));
        mock_recv_buffers.clear();
    }
};

// Test du parsing des messages WELCOME
TEST_F(ClientTest, ParseWelcomeMessage) {
    mock_recv_buffers[10] = "WELCOME 3\n";

    net_process_incoming(10, &game, &events, &config);

    EXPECT_EQ(game.me_absolute, 3);
}

// Test du parsing de la main (HAND_DATA)
TEST_F(ClientTest, ParseHandData) {
    game.me_absolute = (direction_t)1;
    // Format: HAND_DATA valeur couleur ...
    mock_recv_buffers[10] = "HAND_DATA 14 0 13 0\n";  // As et Roi de Pique

    net_process_incoming(10, &game, &events, &config);

    // Vérification via les bits de la main (As = bit 14, Roi = bit 13)
    EXPECT_TRUE(game.player_list[1].hand.suits[0] &
                (1 << 12));  // Ace: bit = 14-2
    EXPECT_TRUE(game.player_list[1].hand.suits[0] &
                (1 << 11));  // King: bit = 13-2
}

// Test de l'envoi d'enchère (net_send_bid)
TEST_F(ClientTest, SendBidFormatting) {
    bid_t bid = {(direction_t)0, BID_CALL, 3, (color_t)2};  // 3 Coeur
    config.server_fd = 10;

    net_send_bid(10, bid, &config);

    EXPECT_STREQ(last_sent_data.c_str(), "BID_CALL 3 2\n");
}

// Test de traitement de messages multiples (Fragmentation réseau)
TEST_F(ClientTest, MultiMessageInOneBuffer) {
    mock_recv_buffers[10] = "WELCOME 0\nUPDATE_DUMMY 2 14 0\n";

    net_process_incoming(10, &game, &events, &config);

    EXPECT_EQ(game.me_absolute, 0);
    EXPECT_EQ(game.dummy, 2);
    EXPECT_TRUE(game.player_list[2].hand.suits[0] &
                (1 << 12));  // Ace: bit = 14-2
}