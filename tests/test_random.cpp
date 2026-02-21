#include <gtest/gtest.h>
#include <ctime> 
#include "../include/core/random.h" 

TEST(RandomSeed, SetSeed10) 
{   
    set_seed_rand(10);
    int resultat = rand();
    srand(10);
    int valeur_attendu = rand(); 
    EXPECT_EQ(resultat, valeur_attendu);
}

TEST(RandomSeed, GetNumber0) 
{   
    set_seed_rand(0);
    int resultat = get_random_number();
    srand(0);
    int valeur_attendu = rand(); 
    EXPECT_EQ(resultat, valeur_attendu);
}

TEST(RandomSeed, SetSeedDefault) 
{
    time_t t_before = time(NULL);
    set_random_default();
    int resultat = rand();
    srand(time(NULL)+getpid() - (time(NULL) - t_before));
    int valeur_attendu = rand(); 
    EXPECT_EQ(resultat, valeur_attendu);
}

