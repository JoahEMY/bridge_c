/**
 * @file random.h
 * @brief generate seed for random number generator.
 */

#ifndef RANDOM_H
#define RANDOM_H

#ifdef __cplusplus
extern "C" {
#endif

//Fonction qui renvoie un nombre aléatoire selon la seed, le seed détermine la fonction utilisé
int get_random_number();
void set_seed_rand(int argv_seed);
void set_random_default();

#ifdef __cplusplus
}
#endif

#endif // RANDOM_H