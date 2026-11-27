#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <string.h>

int recu = 0, cpt = 1, periode;
int tube[2];
pid_t pid_fils;
time_t t;

void pere(){
    char msg[512] = "Je suis ton pere...";
    size_t len = strlen(msg);
    int n = snprintf(msg + len, sizeof(msg) - len, " %d envoye a %s", cpt, (time(&t), ctime(&t)));
    write(tube[1], msg, strlen(msg) + 1);
    kill(pid_fils, SIGUSR1);
    alarm(periode);
}

void fils(){
    char buf[512];
    read(tube[0], buf, sizeof(buf));
    printf("Fils - recu de mon pere : %s", buf);
}

void traiter(int s){
    recu = 1;
    if(s == SIGALRM) pere();
    else if(s == SIGUSR1) fils();
}

int main(int argc, char * argv[]){
    if(argc < 3){
        fprintf(stderr, "Usage : %s NE\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    int nb_msg = atoi(argv[2]);
    periode = atoi(argv[1]);
    
    if(pipe(tube) == -1){
        perror("Erreur : tube");
        exit(EXIT_FAILURE);
    }

    sigset_t blocage, attente;
    sigemptyset(&blocage);
    sigaddset(&blocage, SIGALRM);
    sigaddset(&blocage, SIGUSR1);
    sigprocmask(SIG_BLOCK, &blocage, &attente);

    struct sigaction act;
    act.sa_handler = traiter;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    if(sigaction(SIGALRM, &act, NULL) < 0){
        perror("Erreur : sigaction\n");
        exit(EXIT_FAILURE);
    }
    if(sigaction(SIGUSR1, &act, NULL) < 0){
        perror("Erreur : sigaction\n");
        exit(EXIT_FAILURE);
    }
    switch (pid_fils = fork()){
        case -1:
            perror("Erreur : fork");
            exit(EXIT_FAILURE);
        case 0:
            close(tube[1]);
            sigdelset(&attente, SIGUSR1);
            for(int i = 0; i < nb_msg; i++){
                if(sigprocmask(SIG_SETMASK, &blocage, NULL) < 0){
                    perror("Erreur : sigprocmask\n");
                    exit(EXIT_FAILURE);
                }
                while(!recu) sigsuspend(&attente);
                recu = 0;
            }
            close(tube[0]);
            printf("Fils - Je me termine a %s", (time(&t), ctime(&t)));
            exit(1);
        default:
            break;
    }
    close(tube[0]);
    alarm(periode);
    sigdelset(&attente, SIGALRM);
    for(cpt; cpt < nb_msg+1; cpt++){
        if(sigprocmask(SIG_SETMASK, &blocage, NULL) < 0){
            perror("Erreur : sigprocmask\n");
            exit(EXIT_FAILURE);
        }
        while(!recu){
            printf("\tPere - Je travaille sur les envoies\n");
            sigsuspend(&attente);
        }
        recu = 0;
    }
    close(tube[1]);
    wait(NULL);
    printf("\tPere - Je me termine en dernier a %s\n", (time(&t), ctime(&t)));
    return 1;
}