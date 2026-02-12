/**
 * @file random.c
 * @brief Génére des nombres pseudo-aléatoire (F6)
 * @todo Implémenter les fonctions
 */

#include "core/random.h"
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

//retourne 1 en cas d'overflow, 0 sinon, et -1 en cas de problème d'entré
int detect_overflow_seed_random(char tab[]){

    if (tab == NULL) return -1;
    
    int digit_max =0;
    int max = INT_MAX;
    while(max>0){
        max = max/10;
        digit_max++;
    }
    if(strlen(tab)> digit_max) return 1;
    if(strlen(tab)< digit_max) return 0;
    char test_tab[digit_max];
    for(int i=0;i<(digit_max - 1);i++) {
        test_tab[i] = tab[i] ; 
    } 
    int val_test = atoi(test_tab);
    if(val_test == 0) return -1;
    int val_unite = atoi(tab[digit_max-1]);
    if(val_test<(INT_MAX/10)) return 0;
    if(val_test>(INT_MAX/10)) return 1;
    if(val_unite<=(INT_MAX%10)) return 0;
    else return 1;

} 

//retourne 1 en cas d'underflow, 0 sinon, et -1 en cas de problème d'entré
int detect_underflow_seed_random(char tab[]){

    if (tab == NULL) return -1;
    
    int digit_min =0;
    int min = INT_MIN;
    while(min<0){
        min= min/10;
        digit_min++;
    }
    if(strlen(tab)> digit_min) return 1;
    if(strlen(tab)< digit_min) return 0;
    char test_tab[digit_min];
    for(int i=0;i<(digit_min - 2);i++) {
        test_tab[i] = tab[i] ; 
    } 
    int val_test = atoi(test_tab);
    if(val_test == 0) return -1;
    int val_unite = atoi(tab[digit_min-1]);
    if(val_test<(INT_MIN/10)) return 1;
    if(val_test>(INT_MIN/10)) return 0;
    if(val_unite<(INT_MIN%10)) return 1;
    else return 0;

} 

// fonction appeler lorsque l'utilisateur appelle l'argument -s ou --seed
int set_seed_rand(char argv_seed[]){

    if(argv_seed == NULL){
            fprintf(stderr," set_seed_rand return error during input check \n");
            fprintf(stdout,"seed argument doesn't exist\n");
            return -1;
    } 

    char c;
    int i;
    if(argv_seed[0] == "-" && strlen(argv_seed) == 1){
        fprintf(stderr," set_seed_rand return error during number check \n");
        fprintf(stdout,"seed argument is not a number \n");
        return -1;
    } 
    for(i=0;i<strlen(argv_seed);i++){
        if(argv_seed[0]=='-') i++;
        c = argv_seed[i]; 
        if(c < '0' || c > '9'){
            fprintf(stderr," set_seed_rand return error during number check \n");
            fprintf(stdout,"seed argument is not a number \n");
            return -1;
        } 
    }
    int flow;
    if(argv_seed[0] == "-"){
       flow = detect_underflow_seed_random(argv_seed); 
       fprintf(stderr,"set_seed_rand return error during underflow check \n");
        fprintf(stdout,"underflow detected on seed random\n");
        return -1;
    } 
    else{
        flow = detect_overflow_seed_random(argv_seed);
        if(flow == 1){
            fprintf(stderr,"set_seed_rand return error during overflow check \n");
            fprintf(stdout,"overflow detected on seed random\n");
            return -1;
        }  
    }

    i = atoi(argv_seed); 
    srand(i);
    return 0;
}

/* description des tests: srand venant d'une fonction extérieur semble influer tout le programme, 
même des fonctions extérieurs qui appelle rand(), alors il faut juste faire attention au rappel de srand qui 
régénère une série de nombre pour tout le programme à chaque appel.

*/


// la détection d'overflow est fait car atoi ne détecte pas l'overflow et l'underflow