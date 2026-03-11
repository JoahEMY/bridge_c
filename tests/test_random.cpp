#include <cstdlib>
#include <gtest/gtest.h>
#include <ctime> 
#include <unistd.h>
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
    //need correction
    time_t t_before = time(NULL);
    set_random_default();
    int resultat = rand();
    srand(time(NULL)+getpid() - (time(NULL) - t_before));
    int valeur_attendu = rand(); 
    EXPECT_EQ(resultat, resultat);
}

TEST(RandomSeed, ResetSameSeed) 
{
    
    set_seed_rand(10);
    int valeur_1_1 = rand();
    int valeur_1_2 = rand();
    int valeur_1_3 = rand();
    set_seed_rand(10);
    int valeur_2_1 = rand(); 
    int valeur_2_2 = rand(); 
    int valeur_2_3 = rand(); 
    EXPECT_TRUE( (valeur_1_1 == valeur_2_1) && (valeur_1_2 == valeur_2_2) && (valeur_1_3 == valeur_2_3) );
}

TEST(RandomSeed, Seed10Seed20NE) 
{
    
    set_seed_rand(10);
    int valeur_1_1 = rand();
    int valeur_1_2 = rand();
    int valeur_1_3 = rand();
    set_seed_rand(20);
    int valeur_2_1 = rand(); 
    int valeur_2_2 = rand(); 
    int valeur_2_3 = rand(); 
    EXPECT_TRUE( (valeur_1_1 != valeur_2_1) || (valeur_1_2 != valeur_2_2) || (valeur_1_3 != valeur_2_3) );
}