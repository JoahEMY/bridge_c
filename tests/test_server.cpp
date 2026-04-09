#include <gtest/gtest.h>

#include <map>
#include <string>

extern "C" {
#include "core/bidding.h"
#include "core/card.h"
#include "network/client.h"
#include "network/server.h"

// Functions in server.c not declared in server.h
void net_send_hand(int client_fd, hand_t hand, config_info_t *config);
void broadcast_final_contract(bridge_table_t *table);
void broadcast_dummy_hand(bridge_table_t *table);
void on_phase_changed_broadcast(game_phase_t old_phase, game_phase_t new_phase,
                                void *data);
void server_handle_player_action(bridge_table_t *table, int player_idx,
                                 char *msg, config_info_t *config);
bool process_play(bridge_table_t *table, int player_idx, int value, int suit,
                  config_info_t *config, const char *broadcast_msg);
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
    return (ssize_t)len;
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
        mock_recv_buffers.clear();
        for (int i = 0; i < 4; i++) table.player_fds[i] = 0;
    }
};

// --- register_new_client ---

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

TEST_F(ServerTest, RegisterClientVerbose) {
    config.verbose = 1;
    client_t clients[4];
    for (int i = 0; i < 4; i++) clients[i].ID = -1;
    struct sockaddr_in addr;
    register_new_client(clients, &addr, 10, 4, &config);
    EXPECT_EQ(clients[0].FD, 10);
}

TEST_F(ServerTest, RegisterClientNoSlotAvailable) {
    client_t clients[2];
    clients[0].ID = 0;
    clients[1].ID = 1;
    struct sockaddr_in addr;
    // Should not crash — no slot available
    register_new_client(clients, &addr, 99, 2, &config);
    EXPECT_EQ(clients[0].ID, 0);
    EXPECT_EQ(clients[1].ID, 1);
}

// --- table_broadcast ---

TEST_F(ServerTest, TableBroadcast) {
    table.player_fds[0] = 10;
    table.player_fds[1] = 11;
    table_broadcast(&table, "HELLO\n", &config);
    EXPECT_EQ(last_sent_data, "HELLO\n");
}

TEST_F(ServerTest, TableBroadcastSkipsZeroFd) {
    table.player_fds[0] = 0;  // not connected
    table.player_fds[1] = 11;
    table_broadcast(&table, "MSG\n", &config);
    EXPECT_EQ(last_sent_data, "MSG\n");
}

TEST_F(ServerTest, TableBroadcastNullConfig) {
    table.player_fds[0] = 10;
    table_broadcast(&table, "TEST\n", nullptr);
    EXPECT_EQ(last_sent_data, "TEST\n");
}

TEST_F(ServerTest, TableBroadcastDebugMode) {
    config.settings.debug = 1;
    table.player_fds[0] = 10;
    table_broadcast(&table, "DEBUG\n", &config);
    EXPECT_EQ(last_sent_data, "DEBUG\n");
}

// --- shutdown_clients ---

TEST_F(ServerTest, ShutdownClientsClosesAll) {
    client_t clients[3];
    clients[0].ID = 0;
    clients[0].FD = 10;
    clients[1].ID = 1;
    clients[1].FD = 11;
    clients[2].ID = -1;  // empty slot

    shutdown_clients(clients, 3, &config);

    EXPECT_EQ(clients[0].ID, -1);
    EXPECT_EQ(clients[1].ID, -1);
    EXPECT_EQ(clients[2].ID, -1);
}

TEST_F(ServerTest, ShutdownClientsVerbose) {
    config.verbose = 1;
    config.settings.debug = 1;
    client_t clients[1];
    clients[0].ID = 0;
    clients[0].FD = 10;
    shutdown_clients(clients, 1, &config);
    EXPECT_EQ(clients[0].ID, -1);
}

// --- net_send_hand ---

TEST_F(ServerTest, NetSendHandFormatsCorrectly) {
    hand_t hand;
    hand_init(&hand);
    hand_add_card(&hand,
                  card_create((color_t)0, (value_t)14));        // Ace of spades
    hand_add_card(&hand, card_create((color_t)1, (value_t)2));  // 2 of hearts

    net_send_hand(10, hand, &config);

    EXPECT_TRUE(last_sent_data.rfind("HAND_DATA", 0) == 0);
    EXPECT_NE(last_sent_data.find("14 0"), std::string::npos);
    EXPECT_NE(last_sent_data.find("2 1"), std::string::npos);
}

TEST_F(ServerTest, NetSendHandDebugMode) {
    config.settings.debug = 1;
    hand_t hand;
    hand_init(&hand);
    hand_add_card(&hand, card_create((color_t)0, (value_t)10));
    net_send_hand(10, hand, &config);
    EXPECT_TRUE(last_sent_data.rfind("HAND_DATA", 0) == 0);
}

// --- broadcast_final_contract ---

TEST_F(ServerTest, BroadcastFinalContract) {
    table.player_fds[0] = 10;
    game.contract_level = 3;
    game.trump = (color_t)2;
    game.declarer = (direction_t)1;

    broadcast_final_contract(&table);

    EXPECT_NE(last_sent_data.find("FINAL_CONTRACT"), std::string::npos);
    EXPECT_NE(last_sent_data.find("1 3 2"), std::string::npos);
}

// --- broadcast_dummy_hand ---

TEST_F(ServerTest, BroadcastDummyHand) {
    table.player_fds[0] = 10;
    game.dummy = (direction_t)2;
    hand_init(&game.player_list[2].hand);
    hand_add_card(&game.player_list[2].hand,
                  card_create((color_t)0, (value_t)14));

    broadcast_dummy_hand(&table);

    EXPECT_NE(last_sent_data.find("UPDATE_DUMMY"), std::string::npos);
    EXPECT_NE(last_sent_data.find("2"), std::string::npos);
}

// --- on_phase_changed_broadcast ---

TEST_F(ServerTest, PhaseChangedToFinished) {
    table.player_fds[0] = 10;

    on_phase_changed_broadcast(PHASE_PLAY, PHASE_FINISHED, &table);

    EXPECT_EQ(last_sent_data, "GAME_OVER\n");
}

TEST_F(ServerTest, PhaseChangedBiddingToPlay) {
    table.player_fds[0] = 10;
    game.dummy = (direction_t)2;
    game.contract_level = 2;
    game.trump = (color_t)1;
    hand_init(&game.player_list[(int)game.dummy].hand);

    // Should not crash and should broadcast FINAL_CONTRACT + UPDATE_DUMMY
    on_phase_changed_broadcast(PHASE_BIDDING, PHASE_PLAY, &table);

    EXPECT_NE(last_sent_data.find("UPDATE_DUMMY"), std::string::npos);
}

TEST_F(ServerTest, PhaseChangedOther) {
    // Transition that doesn't match any special case — no broadcast
    last_sent_data = "";
    on_phase_changed_broadcast(PHASE_PLAY, PHASE_BIDDING, &table);
    EXPECT_TRUE(last_sent_data.empty());
}

// --- process_bidding ---

TEST_F(ServerTest, ProcessBiddingLogic) {
    game.phase = PHASE_BIDDING;
    table.player_fds[0] = 10;

    process_bidding(&table, 0, (char *)"BID_PASS", 0, 0, &config,
                    "UPDATE_BID_PASS 0 0 0\n");

    EXPECT_TRUE(last_sent_data.find("UPDATE_BID_PASS") != std::string::npos);
}

TEST_F(ServerTest, ProcessBiddingInvalidCommand) {
    game.phase = PHASE_BIDDING;
    bool ret =
        process_bidding(&table, 0, (char *)"UNKNOWN", 0, 0, &config, "MSG\n");
    EXPECT_FALSE(ret);
}

TEST_F(ServerTest, ProcessBiddingCall) {
    game.phase = PHASE_BIDDING;
    table.player_fds[0] = 10;
    // BID_CALL 1 spade - may fail bidding_is_valid without proper state but
    // shouldn't crash
    process_bidding(&table, 0, (char *)"BID_CALL", 1, 0, &config,
                    "UPDATE_BID_CALL 0 1 0\n");
}

TEST_F(ServerTest, ProcessBiddingDouble) {
    game.phase = PHASE_BIDDING;
    process_bidding(&table, 0, (char *)"BID_DOUBLE", 0, 0, &config,
                    "UPDATE_BID_DOUBLE 0 0 0\n");
}

TEST_F(ServerTest, ProcessBiddingRedouble) {
    game.phase = PHASE_BIDDING;
    process_bidding(&table, 0, (char *)"BID_REDOUBLE", 0, 0, &config,
                    "UPDATE_BID_REDOUBLE 0 0 0\n");
}

TEST_F(ServerTest, ProcessBiddingDebugMode) {
    config.settings.debug = 1;
    game.phase = PHASE_BIDDING;
    table.player_fds[0] = 10;
    process_bidding(&table, 0, (char *)"BID_PASS", 0, 0, &config,
                    "UPDATE_BID_PASS 0 0 0\n");
}

// --- process_play ---

TEST_F(ServerTest, ProcessPlayInvalidMove) {
    // With empty game state, move should be invalid
    bool ret = process_play(&table, 0, 14, 0, &config, "UPDATE_PLAY 0 14 0\n");
    EXPECT_FALSE(ret);
}

// --- server_handle_player_action ---

TEST_F(ServerTest, HandlePlayerActionWrongTurn) {
    game.current_player = (direction_t)1;
    table.player_fds[0] = 10;
    char msg[] = "BID_PASS";

    server_handle_player_action(&table, 0, msg, &config);

    EXPECT_NE(last_sent_data.find("ERROR_NOT_YOUR_TURN"), std::string::npos);
}

TEST_F(ServerTest, HandlePlayerActionBidPhase) {
    game.phase = PHASE_BIDDING;
    game.current_player = (direction_t)0;
    table.player_fds[0] = 10;
    char msg[] = "BID_PASS";

    server_handle_player_action(&table, 0, msg, &config);
    // Should attempt bidding (may fail validation but not crash)
}

TEST_F(ServerTest, HandlePlayerActionPlayPhase) {
    game.phase = PHASE_PLAY;
    game.current_player = (direction_t)0;
    table.player_fds[0] = 10;
    char msg[] = "PLAY 14 0";

    server_handle_player_action(&table, 0, msg, &config);
    // Should attempt play (will fail with invalid move -> sends
    // ERROR_INVALID_MOVE)
    EXPECT_NE(last_sent_data.find("ERROR_INVALID_MOVE"), std::string::npos);
}

// --- table_handle_disconnect ---

TEST_F(ServerTest, HandleDisconnect) {
    table.player_fds[0] = 20;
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

TEST_F(ServerTest, HandleDisconnectGameNotStarted) {
    table.player_fds[1] = 30;
    table.players_connected = 1;
    table.game_started = false;

    table_handle_disconnect(&table, 1, &config);

    EXPECT_EQ(table.player_fds[1], 0);
    EXPECT_EQ(table.players_connected, 0);
    // No broadcast when game not started
    EXPECT_TRUE(last_sent_data.empty());
}

TEST_F(ServerTest, HandleDisconnectVerbose) {
    config.verbose = 1;
    table.player_fds[0] = 10;
    table.players_connected = 1;
    table.game_started = false;

    table_handle_disconnect(&table, 0, &config);
    EXPECT_EQ(table.player_fds[0], 0);
}

// --- net_server_status ---

TEST_F(ServerTest, NetServerStatus) {
    client_t clients[2];
    clients[0].ID = 0;
    clients[0].FD = 10;
    clients[1].ID = -1;
    char port[] = "12345";

    int ret = net_server_status(clients, 10, port, 2, 1);
    EXPECT_EQ(ret, 0);
    EXPECT_NE(last_sent_data.find("port:12345"), std::string::npos);
}

// --- Stub functions ---

TEST_F(ServerTest, StubFunctionsReturnZero) {
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    EXPECT_EQ(net_transmit_invitation(addr), 0);
    EXPECT_EQ(net_send_player_history(addr), 0);
    EXPECT_EQ(net_transmit_invit_answer(addr), 0);
    EXPECT_EQ(net_set_status(42), 0);

    // net_update_player_history should not crash
    net_update_player_history(addr, (char *)"wins", 1, true);
}
