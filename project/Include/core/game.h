/**
 * @file game.h
 * @brief Core game logic and state management for Bridge.
 * @details This file manages the game state, bidding, and the move history.
 */

#ifndef GAME_H
#define GAME_H

#include "card.h"
#include "player.h"
#include "type.h"

/* Forward declaration for the recursive history pointer */
typedef struct game game_t;

/**
 * @struct fold_t
 * @brief Represents a single trick (pli) being played.
 */
typedef struct fold {
    card_t placed_card[4]; /** Cards played in the current trick. */
    card_t best_card;      /** The card currently winning the trick. */
    direction_t winner;    /** Direction of the player winning the trick. */
} fold_t;

/**
 * @struct bid_t
 * @brief Represents a bid during the auction phase (F37).
 */
typedef struct bid {
    int amount;    /** Number of tricks bid (1-7). */
    color_t color; /** Trump suit chosen for the bid. */
    countered_state_t countered_state;
} bid_t;

/**
 * @struct game_t
 * @brief The global state of a Bridge game.
 */
struct game {
    player_t player_list[4];    /** The four players. */
    direction_t current_player; /** Whose turn it is to play or bid. */
    direction_t dummy;          /** The dummy player (le mort) whose cards are visible. */
    color_t trump;              /** The contract's trump suit. */
    fold_t current_fold;        /** State of the trick currently on the table. */
    game_t *history;            /** Pointer to the previous game state for Undo/Redo. */
    bid_t bidding_state;        /** Current highest bid in the auction. */
};

// ============================================================================
// Fonctions de gestion du jeu
// ============================================================================

/**
 * @brief Initialise une nouvelle partie
 */
void game_init(game_t *state);

/**
 * @brief Distribue les 52 cartes aux 4 joueurs (Fisher-Yates)
 */
void game_deal(game_t *state);

/**
 * @brief Vérifie si un coup (carte) est légal
 */
bool game_is_legal_move(const game_t *state, direction_t player, card_t card);

/**
 * @brief Joue une carte
 * @return true si le coup a été joué, false sinon
 */
bool game_play_card(game_t *state, direction_t player, card_t card);

/**
 * @brief Détermine le gagnant du pli courant
 */
direction_t game_trick_winner(const game_t *state);

/**
 * @brief Vérifie si la partie est terminée
 */
bool game_is_finished(const game_t *state);

/**
 * @brief Calcule le score final
 */
int game_calculate_score(const game_t *state);

/**
 * @brief Retourne le partenaire d'un joueur
 */
direction_t get_partner(direction_t player);

/**
 * @brief Retourne le joueur suivant
 */
direction_t get_next_player(direction_t player);

#endif // GAME_H
