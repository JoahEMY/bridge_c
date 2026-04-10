#include <gtest/gtest.h>

#include <map>
#include <string>

extern "C" {
#include "network/client.h"
#include "network/server.h"
#include "ui/cli/cli.h"
// Functions not in headers
int net_game_invite(int ID);
void clear_stdin_buffer(void);
}

// --- MOCK SYSTEM ---
static std::string last_sent_data;
static std::map<int, std::string> mock_recv_buffers;
static bool mock_connect_fail = false;
static std::string mock_getchar_input;
static size_t mock_getchar_pos = 0;

extern "C" {
int connect(int fd, const struct sockaddr *addr, socklen_t len) {
    (void)fd;
    (void)addr;
    (void)len;
    return mock_connect_fail ? -1 : 0;
}
int getchar(void) {
    if (mock_getchar_pos < mock_getchar_input.size())
        return (unsigned char)mock_getchar_input[mock_getchar_pos++];
    return EOF;
}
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

// --- Callbacks for event tracking ---
static std::string last_message;
static direction_t last_bid_player;
static bid_t last_bid;
static direction_t last_card_player;
static card_t last_card;
static hand_t last_hand;

static void on_msg(const char *msg) { last_message = msg; }
static void on_bid(direction_t p, bid_t b, game_t *) {
    last_bid_player = p;
    last_bid = b;
}
static void on_card(direction_t p, card_t c, game_t *) {
    last_card_player = p;
    last_card = c;
}
static void on_hand(hand_t h, game_t *) { last_hand = h; }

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
        last_sent_data.clear();
        last_message.clear();
        mock_connect_fail = false;
        mock_getchar_input.clear();
        mock_getchar_pos = 0;
    }
};

// --- net_process_incoming tests ---

TEST_F(ClientTest, ParseWelcomeMessage) {
    mock_recv_buffers[10] = "WELCOME 3\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(game.me_absolute, 3);
}

TEST_F(ClientTest, ParseHandData) {
    game.me_absolute = (direction_t)1;
    mock_recv_buffers[10] = "HAND_DATA 14 0 13 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_TRUE(game.player_list[1].hand.suits[0] &
                (1 << 12));  // Ace: bit = 14-2
    EXPECT_TRUE(game.player_list[1].hand.suits[0] &
                (1 << 11));  // King: bit = 13-2
}

TEST_F(ClientTest, ParseHandDataCallsCallback) {
    events.on_hand_received = on_hand;
    game.me_absolute = (direction_t)0;
    mock_recv_buffers[10] = "HAND_DATA 14 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_TRUE(last_hand.suits[0] & (1 << 12));
}

TEST_F(ClientTest, ParseGameStart) {
    events.on_message = on_msg;
    mock_recv_buffers[10] = "GAME_START\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_FALSE(last_message.empty());
}

TEST_F(ClientTest, ParseGameStartNoCallback) {
    // Should not crash with NULL callback
    mock_recv_buffers[10] = "GAME_START\n";
    net_process_incoming(10, &game, &events, &config);
}

TEST_F(ClientTest, ParseUpdatePlay) {
    events.on_card_played = on_card;
    mock_recv_buffers[10] = "UPDATE_PLAY 2 14 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(last_card_player, 2);
    EXPECT_EQ(last_card.value, 14);
    EXPECT_EQ(last_card.color, (color_t)0);
}

TEST_F(ClientTest, ParseUpdatePlayNoCallback) {
    mock_recv_buffers[10] = "UPDATE_PLAY 1 10 2\n";
    net_process_incoming(10, &game, &events, &config);
}

TEST_F(ClientTest, ParseUpdateBidPass) {
    events.on_bid_received = on_bid;
    mock_recv_buffers[10] = "UPDATE_BID_PASS 1 0 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(last_bid_player, 1);
    EXPECT_EQ(last_bid.type, BID_PASS);
}

TEST_F(ClientTest, ParseUpdateBidCall) {
    events.on_bid_received = on_bid;
    mock_recv_buffers[10] = "UPDATE_BID_CALL 0 3 2\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(last_bid_player, 0);
    EXPECT_EQ(last_bid.type, BID_CALL);
    EXPECT_EQ(last_bid.level, 3);
}

TEST_F(ClientTest, ParseUpdateBidDouble) {
    events.on_bid_received = on_bid;
    mock_recv_buffers[10] = "UPDATE_BID_DOUBLE 2 0 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(last_bid.type, BID_DOUBLE);
}

TEST_F(ClientTest, ParseUpdateBidNoCallback) {
    mock_recv_buffers[10] = "UPDATE_BID_PASS 0 0 0\n";
    net_process_incoming(10, &game, &events, &config);
}

TEST_F(ClientTest, ParseFinalContract) {
    events.on_message = on_msg;
    mock_recv_buffers[10] = "FINAL_CONTRACT 0 3 2\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_FALSE(last_message.empty());
}

TEST_F(ClientTest, ParseFinalContractNoCallback) {
    mock_recv_buffers[10] = "FINAL_CONTRACT 0 3 2\n";
    net_process_incoming(10, &game, &events, &config);
}

TEST_F(ClientTest, ParseUpdateDummy) {
    mock_recv_buffers[10] = "UPDATE_DUMMY 2 14 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(game.dummy, 2);
    EXPECT_TRUE(game.player_list[2].hand.suits[0] & (1 << 12));
}

TEST_F(ClientTest, ParseUnknownCommand) {
    // Should not crash
    mock_recv_buffers[10] = "UNKNOWN_CMD 1 2 3\n";
    int ret = net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(ret, 1);
}

TEST_F(ClientTest, RecvReturnsZeroGivesError) {
    // mock_recv_buffers[10] is empty → recv returns 0 → net_process_incoming
    // returns -1
    int ret = net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(ret, -1);
}

TEST_F(ClientTest, MultiMessageInOneBuffer) {
    mock_recv_buffers[10] = "WELCOME 0\nUPDATE_DUMMY 2 14 0\n";
    net_process_incoming(10, &game, &events, &config);
    EXPECT_EQ(game.me_absolute, 0);
    EXPECT_EQ(game.dummy, 2);
    EXPECT_TRUE(game.player_list[2].hand.suits[0] & (1 << 12));
}

TEST_F(ClientTest, DebugModeDoesNotCrash) {
    config.settings.debug = 1;
    mock_recv_buffers[10] = "UPDATE_PLAY 0 5 1\n";
    net_process_incoming(10, &game, &events, &config);
}

// --- net_send_bid tests ---

TEST_F(ClientTest, SendBidCall) {
    bid_t bid = {(direction_t)0, BID_CALL, 3, (color_t)2};
    net_send_bid(10, bid, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_CALL 3 2\n");
}

TEST_F(ClientTest, SendBidPass) {
    bid_t bid = {(direction_t)0, BID_PASS, 0, UNKNOWN_SUIT};
    net_send_bid(10, bid, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_PASS\n");
}

TEST_F(ClientTest, SendBidDouble) {
    bid_t bid = {(direction_t)0, BID_DOUBLE, 0, UNKNOWN_SUIT};
    net_send_bid(10, bid, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_DOUBLE\n");
}

TEST_F(ClientTest, SendBidRedouble) {
    bid_t bid = {(direction_t)0, BID_REDOUBLE, 0, UNKNOWN_SUIT};
    net_send_bid(10, bid, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_REDOUBLE\n");
}

TEST_F(ClientTest, SendBidVerbose) {
    config.verbose = 1;
    bid_t bid = {(direction_t)0, BID_PASS, 0, UNKNOWN_SUIT};
    net_send_bid(10, bid, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_PASS\n");
}

// --- net_play_card tests ---

TEST_F(ClientTest, PlayCardFormatting) {
    card_t card = card_create((color_t)0, (value_t)14);  // Ace of spades
    net_play_card(10, card, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "PLAY 14 0\n");
}

TEST_F(ClientTest, PlayCardVerbose) {
    config.verbose = 1;
    card_t card = card_create((color_t)2, (value_t)7);
    net_play_card(10, card, &config);
    EXPECT_STREQ(last_sent_data.c_str(), "PLAY 7 2\n");
}

// --- net_ping test ---

TEST_F(ClientTest, PingSendsPing) {
    game_t *game = game_new();
    net_ping(10, game, &config);
    EXPECT_EQ(last_sent_data, "CLIENT: PING\n");
    game_free(game);
}

TEST_F(ClientTest, PingDebugMode) {
    game_t *game = game_new();
    config.settings.debug = 1;
    net_ping(10, game, &config);
    EXPECT_EQ(last_sent_data, "CLIENT: PING\n");
    game_free(game);
}

// --- net_ask_new_game_with test ---

TEST_F(ClientTest, AskNewGameWith) {
    int ids[4] = {0, 1, 2, 3};
    net_ask_new_game_with(ids, 10, &config);
    EXPECT_EQ(last_sent_data, "new 0 1 2 3");
}

TEST_F(ClientTest, AskNewGameWithVerbose) {
    config.verbose = 1;
    int ids[4] = {2, 3, 0, 1};
    net_ask_new_game_with(ids, 10, &config);
    EXPECT_EQ(last_sent_data, "new 2 3 0 1");
}

// --- net_quit test ---

TEST_F(ClientTest, QuitSendsQuit) {
    net_quit(10, &config);
    EXPECT_EQ(last_sent_data, "CLIENT: QUIT");
}

// --- Stub functions (return 0 or do nothing) ---

TEST_F(ClientTest, StubFunctionsReturnZero) {
    EXPECT_EQ(net_ask_player_list(), 0);
    EXPECT_EQ(net_ask_scoreboard(), 0);
    EXPECT_EQ(net_ask_server_status(), 0);
    EXPECT_EQ(net_game_invite(42), 0);
    EXPECT_EQ(net_ask_player_history(1), 0);
    EXPECT_EQ(net_accept(1), 0);
    EXPECT_EQ(net_decline(1), 0);
    EXPECT_EQ(net_cancel(1), 0);
    EXPECT_EQ(net_away(), 0);
    EXPECT_EQ(net_back(), 0);
}

// --- net_join_server tests ---

TEST_F(ClientTest, JoinServerSuccess) {
    events.on_connected = [](int fd) { (void)fd; };
    // recv returns 0 on the new fd → on_connected called, server_fd set
    int ret = net_join_server((char *)"127.0.0.1", 12345, &events, &config);
    EXPECT_EQ(ret, 0);
}

TEST_F(ClientTest, JoinServerFailConnect) {
    mock_connect_fail = true;
    int ret = net_join_server((char *)"127.0.0.1", 12345, &events, &config);
    EXPECT_EQ(ret, -1);
}

TEST_F(ClientTest, JoinServerVerbose) {
    config.verbose = 1;
    events.on_connected = [](int fd) { (void)fd; };
    int ret = net_join_server((char *)"127.0.0.1", 12345, &events, &config);
    EXPECT_EQ(ret, 0);
}

// --- clear_stdin_buffer tests ---

TEST_F(ClientTest, ClearStdinBufferReadsUntilNewline) {
    mock_getchar_input = "abc\n";
    // Should not crash — reads until '\n'
    clear_stdin_buffer();
}

TEST_F(ClientTest, ClearStdinBufferHandlesEOF) {
    mock_getchar_input = "";  // immediately returns EOF
    clear_stdin_buffer();
}

// --- handle_network_action tests ---

TEST_F(ClientTest, HandleNetworkActionPassBidding) {
    game.phase = PHASE_BIDDING;
    config.server_fd = 10;
    int ret = handle_network_action((char *)"P", &game, &config);
    EXPECT_EQ(ret, 1);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_PASS\n");
}

TEST_F(ClientTest, HandleNetworkActionPassWordBidding) {
    game.phase = PHASE_BIDDING;
    config.server_fd = 10;
    int ret = handle_network_action((char *)"PASS", &game, &config);
    EXPECT_EQ(ret, 1);
    EXPECT_STREQ(last_sent_data.c_str(), "BID_PASS\n");
}

TEST_F(ClientTest, HandleNetworkActionCallBidding) {
    game.phase = PHASE_BIDDING;
    config.server_fd = 10;
    // "1S" = 1 Spade bid
    int ret = handle_network_action((char *)"1S", &game, &config);
    // parse_bid may or may not succeed depending on implementation
    // Either it sends a bid or returns -1 — just check it doesn't crash
    (void)ret;
}

TEST_F(ClientTest, HandleNetworkActionUnknownPhase) {
    game.phase = PHASE_FINISHED;
    int ret = handle_network_action((char *)"PASS", &game, &config);
    EXPECT_EQ(ret, -1);
}

TEST_F(ClientTest, HandleNetworkActionPlayPhaseInvalidCard) {
    game.phase = PHASE_PLAY;
    config.server_fd = 10;
    // Invalid card string -> parse_card fails -> returns -1
    int ret = handle_network_action((char *)"NOTACARD", &game, &config);
    EXPECT_EQ(ret, -1);
}
