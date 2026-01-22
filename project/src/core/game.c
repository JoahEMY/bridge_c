/**
 * @file game.c
 * @brief Implémentation de la logique de jeu du Bridge
 */

#include "core/game.h"
#include <stdlib.h>
#include <time.h>

// ============================================================================
// Utilitaires
// ============================================================================

direction_t get_partner(direction_t player) {
    return (direction_t)((player + 2) % 4);
}

direction_t get_next_player(direction_t player) {
    return (direction_t)((player + 1) % 4);
}

// ============================================================================
// Initialisation
// ============================================================================

void game_init(game_state_t *state) {
    // Initialiser les mains vides
    for (int i = 0; i < 4; i++) {
        hand_init(&state->hands[i]);
    }
    
    state->current_player = NORTH;
    
    // Contrat par défaut
    state->contract.level = 0;
    state->contract.trump = NO_TRUMP;
    state->contract.doubled = false;
    state->contract.redoubled = false;
    state->contract.declarer = NORTH;
    state->contract.dummy = SOUTH;
    
    // Scores
    state->tricks_ns = 0;
    state->tricks_ew = 0;
    
    // Pli courant
    state->current_trick.cards_played = 0;
    state->current_trick.leader = NORTH;
    
    // Vulnérabilité
    state->ns_vulnerable = false;
    state->ew_vulnerable = false;
    
    state->phase = PHASE_BIDDING;
}

// ============================================================================
// Distribution (Fisher-Yates)
// ============================================================================

void game_deal(game_state_t *state) {
    // Créer le deck de 52 cartes
    card_t deck[52];
    int idx = 0;
    
    for (int color = CLUB; color <= SPADE; color++) {
        for (int value = TWO; value <= ACE; value++) {
            deck[idx++] = card_create((color_t)color, (value_t)value);
        }
    }
    
    // Mélange de Fisher-Yates
    srand((unsigned int)time(NULL));
    for (int i = 51; i > 0; i--) {
        int j = rand() % (i + 1);
        card_t temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
    
    // Réinitialiser les mains
    for (int i = 0; i < 4; i++) {
        hand_init(&state->hands[i]);
    }
    
    // Distribuer 13 cartes à chaque joueur
    for (int i = 0; i < 52; i++) {
        hand_add_card(&state->hands[i % 4], deck[i]);
    }
}

// ============================================================================
// Validation des coups
// ============================================================================

bool game_is_valid_play(const game_state_t *state, direction_t player, card_t card) {
    // Vérifier que c'est bien au tour du joueur
    if (state->current_player != player) {
        return false;
    }
    
    // Vérifier que le joueur possède la carte
    if (!hand_has_card(&state->hands[player], card)) {
        return false;
    }
    
    // Obligation de fournir
    if (state->current_trick.cards_played > 0) {
        color_t led = state->current_trick.led_suit;
        // Si le joueur a des cartes dans la couleur demandée
        if (hand_has_color(&state->hands[player], led)) {
            // Il doit jouer cette couleur
            if (card.color != led) {
                return false;
            }
        }
    }
    
    return true;
}

// ============================================================================
// Jouer une carte
// ============================================================================

bool game_play_card(game_state_t *state, direction_t player, card_t card) {
    if (!game_is_valid_play(state, player, card)) {
        return false;
    }
    
    // Retirer la carte de la main
    hand_remove_card(&state->hands[player], card);
    
    // Ajouter au pli courant
    int idx = state->current_trick.cards_played;
    state->current_trick.cards[player] = card;
    
    if (idx == 0) {
        // Premier joueur du pli
        state->current_trick.leader = player;
        state->current_trick.led_suit = card.color;
    }
    
    state->current_trick.cards_played++;
    
    // Passer au joueur suivant
    state->current_player = get_next_player(player);
    
    // Si le pli est complet (4 cartes)
    if (state->current_trick.cards_played == 4) {
        direction_t winner = game_trick_winner(state);
        
        // Compter la levée
        if (winner == NORTH || winner == SOUTH) {
            state->tricks_ns++;
        } else {
            state->tricks_ew++;
        }
        
        // Préparer le prochain pli
        state->current_trick.cards_played = 0;
        state->current_trick.leader = winner;
        state->current_player = winner;
        
        // Vérifier fin de partie
        if (state->tricks_ns + state->tricks_ew == 13) {
            state->phase = PHASE_FINISHED;
        }
    }
    
    return true;
}

// ============================================================================
// Déterminer le gagnant du pli
// ============================================================================

direction_t game_trick_winner(const game_state_t *state) {
    direction_t winner = state->current_trick.leader;
    card_t best = state->current_trick.cards[winner];
    
    color_t trump = state->contract.trump;
    color_t led = state->current_trick.led_suit;
    
    for (int i = 0; i < 4; i++) {
        direction_t player = (direction_t)i;
        if (player == winner) continue;
        
        card_t card = state->current_trick.cards[player];
        
        bool card_wins = false;
        
        if (trump != NO_TRUMP) {
            // Avec atout
            if (card.color == trump && best.color != trump) {
                // L'atout bat tout
                card_wins = true;
            } else if (card.color == trump && best.color == trump) {
                // Les deux sont atout, le plus fort gagne
                card_wins = (card.value > best.value);
            } else if (card.color == led && best.color == led) {
                // Même couleur que l'entame
                card_wins = (card.value > best.value);
            }
        } else {
            // Sans atout
            if (card.color == led && best.color == led) {
                card_wins = (card.value > best.value);
            }
        }
        
        if (card_wins) {
            winner = player;
            best = card;
        }
    }
    
    return winner;
}

// ============================================================================
// État de la partie
// ============================================================================

bool game_is_finished(const game_state_t *state) {
    return state->phase == PHASE_FINISHED;
}

int game_calculate_score(const game_state_t *state) {
    // TODO: Implémenter le calcul complet du score
    // Pour l'instant, retourne juste la différence de levées
    int contract_tricks = state->contract.level + 6;
    int declarer_tricks;
    
    if (state->contract.declarer == NORTH || state->contract.declarer == SOUTH) {
        declarer_tricks = state->tricks_ns;
    } else {
        declarer_tricks = state->tricks_ew;
    }
    
    return declarer_tricks - contract_tricks;
}
