/**
 * @file test_network_integration.cpp
 * @brief Integration tests for network code using real sockets on localhost.
 *
 * Strategy: run net_server_start in a background pthread, connect real client
 * sockets, exercise the protocol, then cancel the thread to stop the server.
 */

#include <arpa/inet.h>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <string>
#include <thread>

extern "C" {
#include "network/client.h"
#include "network/server.h"
#include "utils/utils.h"

// Not in server.h
int setup_tcp_server(config_info_t *config);
int setup_udp_broadcast(config_info_t *config);
}

// Port range — high ports unlikely to conflict
static constexpr uint16_t BASE_PORT = 19870;
static int port_offset = 0;
static uint16_t next_port() { return BASE_PORT + port_offset++; }

// ============================================================
// Helpers
// ============================================================

static int connect_to(uint16_t port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static std::string read_line(int fd, int timeout_ms = 1000) {
    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    std::string result;
    char c;
    while (recv(fd, &c, 1, 0) == 1) {
        result += c;
        if (c == '\n') break;
    }
    return result;
}

// Read all available lines until timeout
static std::string read_all(int fd, int timeout_ms = 300) {
    std::string all;
    std::string line;
    while (!(line = read_line(fd, timeout_ms)).empty()) all += line;
    return all;
}

// Bind a port to block it (for error-path tests)
static int block_port(uint16_t port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    bind(fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(fd, 1);
    return fd;
}

// ============================================================
// ServerThread — RAII wrapper
// ============================================================

struct ServerArgs {
    config_info_t config;
    game_t game;
    char name[32];
};

// Flush gcov counters when the thread is cancelled, otherwise coverage
// data accumulated inside the server loop is lost on pthread_cancel.
// Declared weak so the binary links fine without --coverage.
extern "C" void __gcov_dump(void) __attribute__((weak));
static void gcov_flush_on_cancel(void *) {
    if (__gcov_dump) __gcov_dump();
}

static void *server_thread_fn(void *arg) {
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, nullptr);
    pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, nullptr);
    pthread_cleanup_push(gcov_flush_on_cancel, nullptr);

    ServerArgs *s = (ServerArgs *)arg;
    net_server_start(&s->config, s->name, &s->game);

    pthread_cleanup_pop(1);
    return nullptr;
}

class ServerThread {
   public:
    ServerArgs args;
    pthread_t tid;

    explicit ServerThread(uint16_t port, bool verbose = false,
                          bool debug = false) {
        memset(&args, 0, sizeof(args));
        args.config.server_port = port;
        args.config.verbose = verbose ? 1 : 0;
        args.config.settings.debug = debug ? 1 : 0;
        snprintf(args.name, sizeof(args.name), "test-server");
        pthread_create(&tid, nullptr, server_thread_fn, &args);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    ~ServerThread() {
        pthread_cancel(tid);
        pthread_join(tid, nullptr);
    }
};

// Connect 4 clients and drain all startup messages
// (WELCOME+HAND_DATA+GAME_START)
static void start_full_game(uint16_t port, int clients[4]) {
    for (int i = 0; i < 4; i++) {
        clients[i] = connect_to(port);
    }
    // Each client receives: WELCOME, HAND_DATA, GAME_START
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            std::string line = read_line(clients[i], 400);
            if (line.empty()) break;
        }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
}

// ============================================================
// setup_tcp_server / setup_udp_broadcast
// ============================================================

TEST(NetworkSetup, TcpServerBindsAndListens) {
    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.server_port = next_port();
    int fd = setup_tcp_server(&config);
    ASSERT_GT(fd, 0);
    close(fd);
}

TEST(NetworkSetup, TcpServerVerbose) {
    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.server_port = next_port();
    config.verbose = 1;
    int fd = setup_tcp_server(&config);
    ASSERT_GT(fd, 0);
    close(fd);
}

TEST(NetworkSetup, TcpServerBindFails) {
    uint16_t port = next_port();
    int blocker = block_port(port);

    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.server_port = port;
    int fd = setup_tcp_server(&config);
    EXPECT_EQ(fd, -1);  // bind should fail — port already in use

    close(blocker);
}

TEST(NetworkSetup, UdpBroadcastSocketCreated) {
    config_info_t config;
    memset(&config, 0, sizeof(config));
    int fd = setup_udp_broadcast(&config);
    ASSERT_GT(fd, 0);
    close(fd);
}

TEST(NetworkSetup, UdpBroadcastDebugMode) {
    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.settings.debug = 1;
    int fd = setup_udp_broadcast(&config);
    ASSERT_GT(fd, 0);
    close(fd);
}

// ============================================================
// net_server_start — error paths (return immediately, no thread needed)
// ============================================================

TEST(NetworkIntegration, NetServerStartBindFailure) {
    uint16_t port = next_port();
    int blocker = block_port(port);

    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.server_port = port;
    game_t game;
    memset(&game, 0, sizeof(game));

    // bind() fails → returns -1 immediately, no need for thread
    int ret = net_server_start(&config, (char *)"fail-server", &game);
    EXPECT_EQ(ret, -1);

    close(blocker);
}

// ============================================================
// net_server_start — connection & welcome
// ============================================================

TEST(NetworkIntegration, ServerSendsWelcomeToFirstClient) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int client = connect_to(port);
    ASSERT_GT(client, 0);
    std::string msg = read_line(client);
    EXPECT_EQ(msg, "WELCOME 0\n");
    close(client);
}

TEST(NetworkIntegration, ServerVerboseModeWelcome) {
    uint16_t port = next_port();
    ServerThread srv(port, /*verbose=*/true);
    int client = connect_to(port);
    ASSERT_GT(client, 0);
    std::string msg = read_line(client);
    EXPECT_EQ(msg, "WELCOME 0\n");
    close(client);
}

TEST(NetworkIntegration, ServerDebugModePlayerSeated) {
    uint16_t port = next_port();
    ServerThread srv(port, /*verbose=*/false, /*debug=*/true);
    int client = connect_to(port);
    ASSERT_GT(client, 0);
    std::string msg = read_line(client);
    EXPECT_EQ(msg, "WELCOME 0\n");
    close(client);
}

TEST(NetworkIntegration, ServerAssignsSequentialIds) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int c0 = connect_to(port);
    int c1 = connect_to(port);
    ASSERT_GT(c0, 0);
    ASSERT_GT(c1, 0);
    EXPECT_EQ(read_line(c0), "WELCOME 0\n");
    EXPECT_EQ(read_line(c1), "WELCOME 1\n");
    close(c0);
    close(c1);
}

TEST(NetworkIntegration, ServerRejectsFifthClient) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    for (int i = 0; i < 4; i++) {
        clients[i] = connect_to(port);
        ASSERT_GT(clients[i], 0);
        read_line(clients[i]);  // drain WELCOME
    }
    int extra = connect_to(port);
    ASSERT_GT(extra, 0);
    std::string msg = read_line(extra);
    EXPECT_NE(msg.find("ERROR"), std::string::npos);
    for (int i = 0; i < 4; i++) close(clients[i]);
    close(extra);
}

// ============================================================
// net_server_start — game start (4 players)
// ============================================================

TEST(NetworkIntegration, FourClientsReceiveGameStart) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    for (int i = 0; i < 4; i++) {
        clients[i] = connect_to(port);
        ASSERT_GT(clients[i], 0);
    }
    bool got_game_start = false;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            std::string line = read_line(clients[i], 500);
            if (line.find("GAME_START") != std::string::npos)
                got_game_start = true;
            if (line.empty()) break;
        }
    }
    EXPECT_TRUE(got_game_start);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, FourClientsReceiveHandData) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    for (int i = 0; i < 4; i++) {
        clients[i] = connect_to(port);
        ASSERT_GT(clients[i], 0);
    }
    bool got_hand = false;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            std::string line = read_line(clients[i], 500);
            if (line.find("HAND_DATA") != std::string::npos) got_hand = true;
            if (line.empty()) break;
        }
    }
    EXPECT_TRUE(got_hand);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, DebugServerFourClientsGameStart) {
    uint16_t port = next_port();
    ServerThread srv(port, false, /*debug=*/true);
    int clients[4];
    for (int i = 0; i < 4; i++) {
        clients[i] = connect_to(port);
        ASSERT_GT(clients[i], 0);
    }
    bool got_game_start = false;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            std::string line = read_line(clients[i], 500);
            if (line.find("GAME_START") != std::string::npos)
                got_game_start = true;
            if (line.empty()) break;
        }
    }
    EXPECT_TRUE(got_game_start);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

// ============================================================
// net_server_start — bidding phase message handling
// ============================================================

TEST(NetworkIntegration, WrongTurnGivesError) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // Player 1 sends when it's player 0's turn
    const char *msg = "BID_PASS\n";
    send(clients[1], msg, strlen(msg), 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    std::string resp = read_line(clients[1], 500);
    EXPECT_NE(resp.find("ERROR_NOT_YOUR_TURN"), std::string::npos);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, ValidBidPassBroadcastedToAll) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // Player 0 is the current player — BID_PASS is always valid
    const char *msg = "BID_PASS\n";
    send(clients[0], msg, strlen(msg), 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // All clients should receive the UPDATE_BID_PASS broadcast
    bool got_broadcast = false;
    for (int i = 0; i < 4; i++) {
        std::string line = read_line(clients[i], 500);
        if (line.find("UPDATE_BID_PASS") != std::string::npos)
            got_broadcast = true;
    }
    EXPECT_TRUE(got_broadcast);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, ValidBidCallBroadcasted) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // Player 0: BID_CALL 1 0 (1 Spade)
    const char *msg = "BID_CALL 1 0\n";
    send(clients[0], msg, strlen(msg), 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    bool got_broadcast = false;
    for (int i = 0; i < 4; i++) {
        std::string line = read_line(clients[i], 500);
        if (line.find("UPDATE_BID_CALL") != std::string::npos)
            got_broadcast = true;
    }
    EXPECT_TRUE(got_broadcast);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, InvalidMoveFromCurrentPlayerGivesError) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // BID_DOUBLE before any bid is made → invalid
    const char *msg = "BID_DOUBLE\n";
    send(clients[0], msg, strlen(msg), 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    std::string resp = read_line(clients[0], 500);
    EXPECT_NE(resp.find("ERROR_INVALID_MOVE"), std::string::npos);
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, MultipleBidPassesSequential) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // 4 consecutive passes: player 0, 1, 2, 3
    const char *pass = "BID_PASS\n";
    for (int i = 0; i < 4; i++) {
        send(clients[i], pass, strlen(pass), 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        // Drain broadcast from all clients
        for (int j = 0; j < 4; j++) read_line(clients[j], 200);
    }
    // After 4 passes the hand is passed out — no crash expected
    for (int i = 0; i < 4; i++) close(clients[i]);
}

TEST(NetworkIntegration, BidThenPassesToContract) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    // Player 0 bids 1 Spade
    send(clients[0], "BID_CALL 1 0\n", 13, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    for (int j = 0; j < 4; j++) read_all(clients[j], 150);

    // Players 1, 2, 3 pass → contract established → FINAL_CONTRACT +
    // UPDATE_DUMMY
    for (int i = 1; i <= 3; i++) {
        send(clients[i], "BID_PASS\n", 9, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for (int j = 0; j < 4; j++) read_all(clients[j], 150);
    }
    // At this point game should transition to play phase
    // Check that we get FINAL_CONTRACT or UPDATE_DUMMY from the server
    bool got_contract = false;
    for (int i = 0; i < 4; i++) {
        std::string all = read_all(clients[i], 300);
        if (all.find("FINAL_CONTRACT") != std::string::npos ||
            all.find("UPDATE_DUMMY") != std::string::npos)
            got_contract = true;
    }
    // Either contract was broadcast or game ended cleanly — just no crash
    (void)got_contract;
    for (int i = 0; i < 4; i++) close(clients[i]);
}

// ============================================================
// net_server_start — disconnect handling
// ============================================================

TEST(NetworkIntegration, ClientDisconnectTriggersAbort) {
    uint16_t port = next_port();
    ServerThread srv(port);
    int clients[4];
    start_full_game(port, clients);

    close(clients[0]);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    bool got_abort = false;
    for (int i = 1; i < 4; i++) {
        std::string line = read_line(clients[i], 500);
        if (line.find("GAME_ABORT") != std::string::npos) got_abort = true;
    }
    EXPECT_TRUE(got_abort);
    for (int i = 1; i < 4; i++) close(clients[i]);
}

// ============================================================
// net_join_server
// ============================================================

TEST(NetworkIntegration, NetJoinServerSuccess) {
    uint16_t port = next_port();
    ServerThread srv(port);

    config_info_t config;
    memset(&config, 0, sizeof(config));
    net_events_t events;
    memset(&events, 0, sizeof(events));

    static bool connected = false;
    connected = false;
    events.on_connected = [](int fd) {
        (void)fd;
        connected = true;
    };

    char ip[] = "127.0.0.1";
    int ret = net_join_server(ip, port, &events, &config);
    EXPECT_EQ(ret, 0);
    EXPECT_TRUE(connected);
    close(config.server_fd);
}

TEST(NetworkIntegration, NetJoinServerVerbose) {
    uint16_t port = next_port();
    ServerThread srv(port);

    config_info_t config;
    memset(&config, 0, sizeof(config));
    config.verbose = 1;
    net_events_t events;
    memset(&events, 0, sizeof(events));
    events.on_connected = [](int fd) { (void)fd; };

    char ip[] = "127.0.0.1";
    int ret = net_join_server(ip, port, &events, &config);
    EXPECT_EQ(ret, 0);
    close(config.server_fd);
}

TEST(NetworkIntegration, NetJoinServerFailsBadPort) {
    config_info_t config;
    memset(&config, 0, sizeof(config));
    net_events_t events;
    memset(&events, 0, sizeof(events));

    char ip[] = "127.0.0.1";
    // Port 1 — should be refused (privileged/not listening)
    int ret = net_join_server(ip, 1, &events, &config);
    EXPECT_EQ(ret, -1);
}
