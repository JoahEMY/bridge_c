/**
 * @file game.h
 * @brief Structures de l'état du jeu et logique principale
 */

#ifndef GAME_H
#define GAME_H

#include "card.h"

/**
 * @brief Structure d'une enchère
 */
typedef struct {
    int level;           // Niveau (1-7), 0 = Passe
    color_t trump;       // Couleur d'atout ou NO_TRUMP
    bool is_double;      // Contré
    bool is_redouble;    // Surcontré
} bid_t;

/**
 * @brief Structure d'un pli en cours
 */
typedef struct {
    card_t cards[4];           // Cartes jouées (index = direction)
    int cards_played;          // Nombre de cartes jouées (0-4)
    direction_t leader;        // Joueur qui a entamé
    color_t led_suit;          // Couleur demandée
} trick_t;

/**
 * @brief État complet d'une partie de Bridge
 */
typedef struct {
    // Mains des joueurs (bitboards pour performance)
    hand_t hands[4];
    
    // Joueur dont c'est le tour
    direction_t current_player;
    
    // Contrat actuel
    struct {
        int level;              // 1-7
        color_t trump;          // Atout
        bool doubled;           // Contré
        bool redoubled;         // Surcontré
        direction_t declarer;   // Déclarant
        direction_t dummy;      // Mort
    } contract;
    
    // Score des levées
    int tricks_ns;              // Levées Nord-Sud
    int tricks_ew;              // Levées Est-Ouest
    
    // Pli courant
    trick_t current_trick;
    
    // Vulnérabilité
    bool ns_vulnerable;
    bool ew_vulnerable;
    
    // Phase de jeu
    enum {
        PHASE_BIDDING,
        PHASE_PLAYING,
        PHASE_FINISHED
    } phase;
    
} game_state_t;

// ============================================================================
// Fonctions de gestion du jeu
// ============================================================================

/**
 * @brief Initialise une nouvelle partie
 */
void game_init(game_state_t *state);

/**
 * @brief Distribue les 52 cartes aux 4 joueurs (Fisher-Yates)
 */
void game_deal(game_state_t *state);

/**
 * @brief Vérifie si un coup (carte) est légal
 */
bool game_is_valid_play(const game_state_t *state, direction_t player, card_t card);

/**
 * @brief Joue une carte
 * @return true si le coup a été joué, false sinon
 */
bool game_play_card(game_state_t *state, direction_t player, card_t card);

/**
 * @brief Détermine le gagnant du pli courant
 */
direction_t game_trick_winner(const game_state_t *state);

/**
 * @brief Vérifie si la partie est terminée
 */
bool game_is_finished(const game_state_t *state);

/**
 * @brief Calcule le score final
 */
int game_calculate_score(const game_state_t *state);

/**
 * @brief Retourne le partenaire d'un joueur
 */
direction_t get_partner(direction_t player);

/**
 * @brief Retourne le joueur suivant
 */
direction_t get_next_player(direction_t player);

#endif // GAME_H
