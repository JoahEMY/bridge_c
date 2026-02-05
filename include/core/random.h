/**
 * @file random.h
 * @brief generate seed for random number generator.
 */

#ifndef RANDOM_H
#define RANDOM_H


//Fonction qui renvoie un nombre aléatoire selon la seed, le seed détermine la fonction utilisé
int get_random_number();
void set_random_time_sys();
void set_random_default();

#endif // RANDOM_H