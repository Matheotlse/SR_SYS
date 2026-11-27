#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

int main(int argc, char * argv[]){
    if(argc < 4){
        fprintf(stderr, "Usage : %s NF NBVM NBV\n");
        exit(EXIT_FAILURE);
    }
    int tube[2];
    if(pipe(tube) == -1){
        perror("Erreur : pipe\n");
        exit(EXIT_FAILURE);
    }
    int nb_fils = atoi(argv[1]);
    int max_v = atoi(argv[2]);
    int v_detec = atoi(argv[3]);
    for(int i = 0; i < nb_fils; i++){
        switch(fork()){
            case -1:
                perror("Erreur: fork\n");
                exit(EXIT_FAILURE);
            case 0:
                close(tube[0]);
            default:
                break;
        }
    }
    close(tube[1]);


    for(int i = 0; i < nb_fils; i++) wait(NULL);
    close(tube[0]);
    return 1;
}

