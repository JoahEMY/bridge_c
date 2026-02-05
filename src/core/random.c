/**
 * @file random.c
 * @brief Génére des nombres pseudo-aléatoire (F6)
 * @todo Implémenter les fonctions
 */

#include "core/random.h"
#include <time.h>
#include <stdio.h>
#include <unistd.h>

//aléatoire avec 2 variables, dont le temps sytème, par défaut
void set_random_default() {
    // TODO: À implémenter
    srand(time(NULL)+getpid());
}

//aléatoire qu'avec le temps système
void set_random_time_sys() {
    // TODO: À implémenter
    srand(time(NULL));
}

int get_random_number(){
    return rand();
} 

void set_rand_number(int seed){
    switch (seed){
        case 0:
            set_random_default();
            break;
        case 1:
            set_random_time_sys();
            break;
        //TODO les autres case si nécessaire
        default:
            //ajouter message de warning en sortie standard et d'erreur
            return set_random_default();
    }
}