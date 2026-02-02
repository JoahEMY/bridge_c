/**
 * @file random.c
 * @brief Génére des nombres pseudo-aléatoire (F6)
 * @todo Implémenter les fonctions
 */

#include "core/random.h"
#include <time.h>
#include <stdio.h>


//aléatoire avec 2 variables, dont le temps sytème, par défaut
int random_default() {
    // TODO: À implémenter
    
}

//aléatoire qu'avec le temps système
int random_time_sys() {
    // TODO: À implémenter
    
}

int rand_number(int seed){
    switch (seed){
        case 0:
            return random_default;
        case 1:
            return random_time_sys;
        //TODO les autres case si nécessaire
        default:
            //ajouter message de warning en sortie standard et d'erreur
            return random_default;
    }
}