/**
 * @file test_save_load.cpp
 * @brief Full Round-Trip Integration Tests for the Persistence System (F21)
 *
 * Verifies that state == load(save(state)) across all phases of the game.
 */

#include <gtest/gtest.h>

#include <fstream>
#include <sstream>

extern "C" {
#include "core/card.h"
#include "core/game.h"
#include "core/save.h"
}

/* =========================================================================
 * Deep Equality Helper
 * ========================================================================= */
static testing::AssertionResult GameEquals(const game_t* a, const game_t* b) {
    // Settings (F23)
    if (a->settings.debug != b->settings.debug)
        return testing::AssertionFailure() << "Settings debug mismatch.";
    if (a->settings.random_seed != b->settings.random_seed)
        return testing::AssertionFailure() << "Settings random_seed mismatch.";
    if (a->settings.ai_time != b->settings.ai_time)
        return testing::AssertionFailure() << "Settings ai_time mismatch.";
    if (a->settings.ai_mode != b->settings.ai_mode)
        return testing::AssertionFailure() << "Settings ai_mode mismatch.";
    if (strcmp(a->settings.shuffle_algo, b->settings.shuffle_algo) != 0)
        return testing::AssertionFailure() << "Settings shuffle_algo mismatch.";
    if (a->settings.ai_expecti_depth != b->settings.ai_expecti_depth)
        return testing::AssertionFailure()
               << "Settings ai_expecti_depth mismatch.";
    if (a->settings.ai_pimc_samples != b->settings.ai_pimc_samples)
        return testing::AssertionFailure()
               << "Settings ai_pimc_samples mismatch.";
    if (strcmp(a->settings.ai_expecti_scoring,
               b->settings.ai_expecti_scoring) != 0)
        return testing::AssertionFailure()
               << "Settings ai_expecti_scoring mismatch.";

    // Game State Meta (F24)
    if (a->current_player != b->current_player)
        return testing::AssertionFailure() << "Current player mismatch.";
    if (a->vulnerability != b->vulnerability)
        return testing::AssertionFailure() << "Vulnerability mismatch.";
    if (a->dealer != b->dealer)
        return testing::AssertionFailure() << "Dealer mismatch.";
    if (a->phase != b->phase)
        return testing::AssertionFailure() << "Phase mismatch.";

    // Contract
    if (a->contract_level != b->contract_level)
        return testing::AssertionFailure() << "Contract level mismatch.";
    if (a->contract_level > 0) {
        if (a->trump != b->trump)
            return testing::AssertionFailure() << "Trump mismatch.";
        if (a->declarer != b->declarer)
            return testing::AssertionFailure() << "Declarer mismatch.";
        if (a->dummy != b->dummy)
            return testing::AssertionFailure() << "Dummy mismatch.";
    }

    // Current hands & initial hands
    for (int i = 0; i < 4; i++) {
        direction_t d = (direction_t)i;
        for (int c = CLUB; c <= SPADE; c++) {
            color_t color = (color_t)c;
            if (a->initial_hands[d].suits[color] !=
                b->initial_hands[d].suits[color])
                return testing::AssertionFailure()
                       << "Initial hand mismatch for player " << i << " suit "
                       << c;
            if (a->player_list[d].hand.suits[color] !=
                b->player_list[d].hand.suits[color])
                return testing::AssertionFailure()
                       << "Current hand mismatch for player " << i << " suit "
                       << c;
        }
        if (a->player_list[d].tricks_won != b->player_list[d].tricks_won)
            return testing::AssertionFailure()
                   << "Tricks won mismatch for player " << i;
        if (a->player_list[d].is_ai != b->player_list[d].is_ai)
            return testing::AssertionFailure()
                   << "is_ai mismatch for player " << i;
    }

    // Bidding History
    if (a->bid_count != b->bid_count)
        return testing::AssertionFailure()
               << "Bid count mismatch: " << a->bid_count << " vs "
               << b->bid_count;
    for (int i = 0; i < a->bid_count; i++) {
        if (a->bids[i].type != b->bids[i].type)
            return testing::AssertionFailure()
                   << "Bid type mismatch at index " << i;
        if (a->bids[i].type == BID_CALL) {
            if (a->bids[i].level != b->bids[i].level)
                return testing::AssertionFailure()
                       << "Bid level mismatch at index " << i;
            if (a->bids[i].strain != b->bids[i].strain)
                return testing::AssertionFailure()
                       << "Bid strain mismatch at index " << i;
        }
    }

    // Played tricks (F25)
    if (a->played_trick_count != b->played_trick_count)
        return testing::AssertionFailure()
               << "played_trick_count mismatch: " << a->played_trick_count
               << " vs " << b->played_trick_count;
    for (int t = 0; t < a->played_trick_count; t++) {
        if (a->played_tricks[t].leader != b->played_tricks[t].leader)
            return testing::AssertionFailure()
                   << "Trick " << t << " leader mismatch.";
        if (a->played_tricks[t].winner != b->played_tricks[t].winner)
            return testing::AssertionFailure()
                   << "Trick " << t << " winner mismatch.";
        for (int d = 0; d < 4; d++) {
            if (a->played_tricks[t].cards[d].id !=
                b->played_tricks[t].cards[d].id)
                return testing::AssertionFailure()
                       << "Trick " << t << " card mismatch for player " << d;
        }
    }

    // Current trick (only meaningful in PHASE_PLAY)
    if (a->phase == PHASE_PLAY) {
        // Check if a trick is actually in progress (at least one card played)
        bool trick_in_progress = false;
        for (int d = 0; d < 4; d++) {
            if (a->current_trick.cards[d].id != -1) trick_in_progress = true;
            if (a->current_trick.cards[d].id != b->current_trick.cards[d].id)
                return testing::AssertionFailure()
                       << "current_trick card mismatch for player " << d;
        }
        // Only compare leader if a trick is in progress
        if (trick_in_progress &&
            a->current_trick.leader != b->current_trick.leader)
            return testing::AssertionFailure()
                   << "current_trick leader mismatch.";
    }

    return testing::AssertionSuccess();
}

/* =========================================================================
 * Full Round Trip - Integration Scenarios
 * ========================================================================= */

/** @brief Helper for deterministic deal in tests (N:C, E:D, S:H, W:S) */
static void setup_deterministic_hands(game_t* original) {
    for (int i = 0; i < 4; i++) hand_init(&original->initial_hands[i]);
    for (int id = 0; id < 52; id++) {
        direction_t p = (direction_t)(id / 13);
        card_t c;
        c.id = id;
        c.color = (color_t)(id / 13);
        c.value = (value_t)(2 + (id % 13));
        hand_add_card(&original->initial_hands[p], c);
    }
    for (int i = 0; i < 4; i++)
        original->player_list[i].hand = original->initial_hands[i];
}

TEST(SaveLoadIntegrationTest, BiddingPhaseRoundTrip) {
    game_t* original = game_new();
    setup_deterministic_hands(original);
    original->vulnerability = VULN_NS;
    ASSERT_TRUE(save_play_history(original, "1S P 2S"));

    const char* filename = "/tmp/bridge_rt_bidding.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    EXPECT_TRUE(GameEquals(original, loaded));

    game_free(original);
    game_free(loaded);
}

TEST(SaveLoadIntegrationTest, PlayPhaseRoundTrip) {
    game_t* original = game_new();
    setup_deterministic_hands(original);
    original->vulnerability = VULN_EW;
    /* North bid 4H, everyone passed. North is declarer. East leads. */
    ASSERT_TRUE(save_play_history(original, "P P P 4H P P P"));

    const char* filename = "/tmp/bridge_rt_play.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    EXPECT_TRUE(GameEquals(original, loaded));

    game_free(original);
    game_free(loaded);
}

TEST(SaveLoadIntegrationTest, FinishedPhaseRoundTrip) {
    // 1NT by North, East leads diamonds. With no trump, East wins every trick
    // (only E has diamonds; no one else can follow suit or trump).
    game_t* original = game_new();
    setup_deterministic_hands(original);
    ASSERT_TRUE(save_play_history(original, "1NT P P P"));
    ASSERT_TRUE(save_play_history(original,
                                  "E:AD S:2H W:2S N:2C"
                                  " E:KD S:3H W:3S N:3C"
                                  " E:QD S:4H W:4S N:4C"
                                  " E:JD S:5H W:5S N:5C"
                                  " E:10D S:6H W:6S N:6C"
                                  " E:9D S:7H W:7S N:7C"
                                  " E:8D S:8H W:8S N:8C"
                                  " E:7D S:9H W:9S N:9C"
                                  " E:6D S:10H W:10S N:10C"
                                  " E:5D S:JH W:JS N:JC"
                                  " E:4D S:QH W:QS N:QC"
                                  " E:3D S:KH W:KS N:KC"
                                  " E:2D S:AH W:AS N:AC"));

    ASSERT_EQ(original->phase, PHASE_FINISHED);
    ASSERT_EQ(original->played_trick_count, 13);

    const char* filename = "/tmp/bridge_rt_finished.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    EXPECT_TRUE(GameEquals(original, loaded));
    EXPECT_EQ(loaded->player_list[EAST].tricks_won +
                  loaded->player_list[WEST].tricks_won,
              13);

    game_free(original);
    game_free(loaded);
}

TEST(SaveLoadIntegrationTest, PlayedTricksRoundTrip) {
    game_t* original = game_new();
    setup_deterministic_hands(original);
    /* Auction: N Declarer, E lead. Contract 4H. */
    ASSERT_TRUE(save_play_history(original, "1H P 4H P P P"));
    ASSERT_TRUE(save_play_history(original, "E:AD S:2H W:AS N:AC"));
    ASSERT_TRUE(save_play_history(original, "S:AH W:KS N:KC E:KD"));

    printf("DEBUG: Avant save_to_file\n");
    const char* filename = "/tmp/bridge_rt_tricks.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    printf("DEBUG: Avant load_from_file\n");
    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    printf("DEBUG: Avant GameEquals\n");
    EXPECT_TRUE(GameEquals(original, loaded));

    game_free(original);
    game_free(loaded);
}

TEST(SaveLoadIntegrationTest, CurrentTrickRoundTrip) {
    game_t* original = game_new();
    setup_deterministic_hands(original);
    ASSERT_TRUE(save_play_history(original, "1H P 4H P P P"));
    ASSERT_TRUE(save_play_history(original, "E:AD S:2H W:AS N:AC"));
    ASSERT_TRUE(save_play_history(original, "S:AH W:KS N:KC")); /* Mid-trick */

    const char* filename = "/tmp/bridge_rt_current.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    EXPECT_TRUE(GameEquals(original, loaded));

    game_free(original);
    game_free(loaded);
}

TEST(SaveLoadIntegrationTest, DoubleRedoubleRoundTrip) {
    game_t* original = game_new();
    setup_deterministic_hands(original);
    ASSERT_TRUE(save_play_history(original, "1S X XX P P P"));

    const char* filename = "/tmp/bridge_rt_xx.txt";
    ASSERT_TRUE(save_to_file(original, filename));

    game_t* loaded = game_new();
    ASSERT_TRUE(load_from_file(loaded, filename));
    EXPECT_TRUE(GameEquals(original, loaded));

    EXPECT_EQ(loaded->bids[1].type, BID_DOUBLE);
    EXPECT_EQ(loaded->bids[2].type, BID_REDOUBLE);

    game_free(original);
    game_free(loaded);
}

/* =========================================================================
 * Negative Tests — Robustness of load_from_file() (F21)
 * ========================================================================= */

TEST(SaveLoadRobustnessTest, LoadNonExistentFile) {
    game_t* g = game_new();
    bool result = load_from_file(g, "/tmp/no_exists.txt");
    EXPECT_FALSE(result);
    game_free(g);
}

TEST(SaveLoadRobustnessTest, LoadMissingGameSection) {
    const char* filename = "/tmp/missing_game.txt";
    FILE* f = fopen(filename, "w");
    fprintf(f, "[settings]\ndebug=false\n");
    fclose(f);
    game_t* g = game_new();
    EXPECT_FALSE(load_from_file(g, filename));
    game_free(g);
}

TEST(SaveLoadRobustnessTest, LoadInvalidCardValue) {
    const char* filename = "/tmp/invalid_card.txt";
    FILE* f = fopen(filename, "w");
    fprintf(
        f, "[settings]\n[game]\nNorth\nNorth\n S: Z 14\n H: _\n D: _\n C: _\n");
    fclose(f);
    game_t* g = game_new();
    EXPECT_FALSE(load_from_file(g, filename));
    game_free(g);
}

TEST(SaveLoadRobustnessTest, LoadUnknownSection) {
    const char* filename = "/tmp/unknown_sec.txt";
    FILE* f = fopen(filename, "w");
    fprintf(f, "[bad_section]\nfoo=bar\n");
    fclose(f);
    game_t* g = game_new();
    EXPECT_FALSE(load_from_file(g, filename));
    game_free(g);
}

TEST(SaveLoadRobustnessTest, LoadDuplicateCard) {
    // AS appears in both North's and East's hand — the bitmask check must
    // catch this and reject the file.
    const char* filename = "/tmp/duplicate_card.txt";
    FILE* f = fopen(filename, "w");
    fprintf(f,
            "[settings]\ndebug=false\nrandom-seed=0\nai-time=5\n"
            "ai-mode=random\nai-players=None\n\n"
            "[game]\nNorth\n"
            "North\n"
            " S: A K Q J 10 9 8 7 6 5 4 3 2\n"
            " H: _ _ _\n D: _ _ _\n C: _ _ _\n"
            "East\n"
            " S: A\n" /* duplicate AS */
            " H: K Q J 10 9 8 7 6 5 4 3 2\n"
            " D: _ _ _\n C: _ _ _\n"
            "South\n"
            " S: _ _ _\n"
            " H: A\n D: A K Q J 10 9 8 7 6 5 4 3 2\n C: _ _ _\n"
            "West\n"
            " S: _ _ _\n H: _ _ _\n D: _ _ _\n"
            " C: A K Q J 10 9 8 7 6 5 4 3 2\n\n"
            "Dealer: North\nVulnerability: None\nPhase: bidding\n"
            "Bidding: None\nContract: Pass\nTricks-NS: 0\nTricks-EW: 0\n");
    fclose(f);
    game_t* g = game_new();
    EXPECT_FALSE(load_from_file(g, filename));
    game_free(g);
}

TEST(SaveLoadRobustnessTest, LoadMissingCards) {
    // North has only 12 spades (2S missing), total = 51 cards.
    // The 52-card bitmask check must reject the file.
    const char* filename = "/tmp/missing_card.txt";
    FILE* f = fopen(filename, "w");
    fprintf(f,
            "[settings]\ndebug=false\nrandom-seed=0\nai-time=5\n"
            "ai-mode=random\nai-players=None\n\n"
            "[game]\nNorth\n"
            "North\n"
            " S: A K Q J 10 9 8 7 6 5 4 3\n" /* 2S intentionally absent */
            " H: _ _ _\n D: _ _ _\n C: _ _ _\n"
            "East\n"
            " S: _ _ _\n"
            " H: A K Q J 10 9 8 7 6 5 4 3 2\n"
            " D: _ _ _\n C: _ _ _\n"
            "South\n"
            " S: _ _ _\n H: _ _ _\n"
            " D: A K Q J 10 9 8 7 6 5 4 3 2\n C: _ _ _\n"
            "West\n"
            " S: _ _ _\n H: _ _ _\n D: _ _ _\n"
            " C: A K Q J 10 9 8 7 6 5 4 3 2\n\n"
            "Dealer: North\nVulnerability: None\nPhase: bidding\n"
            "Bidding: None\nContract: Pass\nTricks-NS: 0\nTricks-EW: 0\n");
    fclose(f);
    game_t* g = game_new();
    EXPECT_FALSE(load_from_file(g, filename));
    game_free(g);
}

/* =========================================================================
 * Fuzzing Tests — Parser Robustness (F21)
 * ========================================================================= */

#include <random>
#include <string>

static bool fuzz_test_content(const std::string& content) {
    static int counter = 0;
    std::string filename = "/tmp/fuzz_" + std::to_string(counter++) + ".txt";
    FILE* f = fopen(filename.c_str(), "w");
    fwrite(content.c_str(), 1, content.size(), f);
    fclose(f);
    game_t* g = game_new();
    bool result = load_from_file(g, filename.c_str());
    game_free(g);
    remove(filename.c_str());
    return !result;
}

TEST(SaveLoadFuzzTest, EmptyFile) { EXPECT_TRUE(fuzz_test_content("")); }
TEST(SaveLoadFuzzTest, WhitespaceOnly) {
    EXPECT_TRUE(fuzz_test_content("  \n "));
}
TEST(SaveLoadFuzzTest, CommentsOnly) {
    EXPECT_TRUE(fuzz_test_content("# Comment\n"));
}
TEST(SaveLoadFuzzTest, ExtremelyLongLine) {
    EXPECT_TRUE(
        fuzz_test_content("[settings]\ndebug=" + std::string(10000, 'A')));
}
TEST(SaveLoadFuzzTest, BinaryGarbage) {
    EXPECT_TRUE(fuzz_test_content("\x7F\x45\x4C\x46\x02\x01\x01"));
}
TEST(SaveLoadFuzzTest, NullBytes) {
    std::string content("[game]\0North", 12);
    EXPECT_TRUE(fuzz_test_content(content));
}
TEST(SaveLoadFuzzTest, MalformedSectionHeaders) {
    EXPECT_TRUE(fuzz_test_content("[settings"));
}
TEST(SaveLoadFuzzTest, InvalidKeyValuePairs) {
    EXPECT_TRUE(fuzz_test_content("[settings]\n===\n"));
}
TEST(SaveLoadFuzzTest, NumberOverflow) {
    EXPECT_TRUE(
        fuzz_test_content("[settings]\nrandom-seed=99999999999999999999\n"));
}
TEST(SaveLoadFuzzTest, InvalidDirections) {
    EXPECT_TRUE(fuzz_test_content("[game]\nNORTHWEST\n"));
}
TEST(SaveLoadFuzzTest, InvalidCardFormats) {
    EXPECT_TRUE(fuzz_test_content("[game]\nNorth\nNorth\n S: XX YY\n"));
}

TEST(SaveLoadFuzzTest, RandomizedCorruption) {
    // Crash guard only: verifies the parser doesn't segfault or abort on
    // bit-flipped input. Does not assert any specific return value — a
    // corrupted file may or may not parse successfully depending on which
    // byte was flipped.
    game_t* valid = game_new();
    game_deal(valid);
    const char* vfile = "/tmp/v.txt";
    ASSERT_TRUE(save_to_file(valid, vfile));
    std::ifstream ifs(vfile);
    std::string content((std::istreambuf_iterator<char>(ifs)),
                        std::istreambuf_iterator<char>());
    ifs.close();

    std::mt19937 rng(42);
    for (int i = 0; i < 50; i++) {
        std::string corrupted = content;
        if (!corrupted.empty())
            corrupted[rng() % corrupted.size()] = (char)(rng() % 256);

        std::string cfile = "/tmp/c.txt";
        FILE* f = fopen(cfile.c_str(), "w");
        fwrite(corrupted.c_str(), 1, corrupted.size(), f);
        fclose(f);

        game_t* g = game_new();
        (void)load_from_file(g, cfile.c_str());
        game_free(g);
        remove(cfile.c_str());
    }
    remove(vfile);
    game_free(valid);
    SUCCEED();
}

TEST(SaveLoadFuzzTest, UnicodeAndSpecialChars) {
    EXPECT_TRUE(fuzz_test_content("[settings]\ndebug=真\n"));
}
