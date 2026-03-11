/**
 * @file random.c
 * @brief Génére des nombres pseudo-aléatoire (F6)
 * @todo Implémenter les fonctions
 */

#include "../../include/core/random.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h>
#include <limits.h>

//aléatoire avec 2 variables, le temps sytème et le PID du programme, par défaut
void set_random_default() {
    srand(time(NULL)+getpid());
}

//génère un nombre aléatoire selon la seed, en cas de non inclusion de time.h
int get_random_number(){
    return rand();
}

// fonction appeler lorsque l'utilisateur appelle l'argument -s ou --seed
void set_seed_rand(int argv_seed){
    srand(argv_seed);
}

/* description des tests: srand venant d'une fonction extérieur semble influer tout le programme, 
même des fonctions extérieurs qui appelle rand(), alors il faut juste faire attention au rappel de srand qui 
régénère une série de nombre pour tout le programme à chaque appel.

*/