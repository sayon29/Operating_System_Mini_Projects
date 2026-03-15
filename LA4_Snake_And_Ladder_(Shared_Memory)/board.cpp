#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int dupout;
volatile sig_atomic_t last_signal = 0;

void sig_handler(int sig){
    last_signal = sig;
}

//function to check if a player exists on a cell
int check(int *mp, int x, int n){
    for(int i=0; i<n; i++){
        if(mp[i]==x) return i;
    }
    return -1;
}

//function to print board, snakes, ladders
void print_board(int *mp, int *mb, int n) {
    printf("\033[H\033[2J\033[3J"); 
    
    printf("\n--- SNAKES AND LADDERS BOARD ---\n\n");

    printf("Finished: ");
    for (int i=0; i<n; i++){
        if (mp[i] == 100) printf("%c ", 'A' + i);
    }
    printf("\n\n");

    const char *sep = "+---+---+---+---+---+---+---+---+---+---+";
    
    for (int i = 0; i < 10; i++) {
        printf("%s\n", sep); 

        for (int j = 0; j < 10; j++) {
            int current_val;
            if (i % 2 == 0) current_val = 100 - (i * 10 + j);
            else current_val = 100 - (i * 10 + (9 - j));

            int player_idx = -1;
            if (current_val < 100) {
                player_idx = check(mp, current_val, n);
            }

            if (player_idx != -1) printf("| %c ", 'A' + player_idx);
            else if (current_val == 100) printf("|100");
            else printf("|%3d", current_val);
        }

        printf("|    "); 
        int row_start = (10 - i - 1) * 10 + 1;
        int row_end = (10 - i) * 10;
        for (int k = row_start; k <= row_end; k++) {
            if (mb[k] != 0) {
                if (mb[k] > 0) printf("L(%d->%d) ", k, k + mb[k]);
                else printf("S(%d->%d) ", k, k + mb[k]);
            }
        }
        printf("\n"); 
    }
    printf("%s\n", sep); 

    printf("\nAt Start: ");
    for (int i = 0; i < n; i++) {
        if (mp[i] == 0) printf("%c ", 'A' + i);
    }
    printf("\n\n---------------------------------\n");

    fflush(stdout);
}

int main(int argc, char *argv[]){

    int n = atoi(argv[1]);
    int p = atoi(argv[2]);

    key_t keyb = ftok("/", 65);
    int boardid = shmget(keyb, 101*sizeof(int), 0600);
    int *mb = (int *)shmat(boardid, 0, 0);

    key_t keyp = ftok("/", 66);
    int playerid = shmget(keyp, (n+1)*sizeof(int), 0600);
    int *mp = (int *)shmat(playerid, 0, 0);

    sigset_t mask;
    sigemptyset(&mask);

    signal(SIGUSR1, sig_handler);
    signal(SIGUSR2, sig_handler);

    int pid = getpid();

    char bpid[32];
    sprintf(bpid, "%d", pid);

    //send pid to coordinator
    write(p, bpid, 32);

    print_board(mp, mb, n);

    int ack = 1;
    char ackarg[32];
    sprintf(ackarg, "%d", ack);

    //send acknowledgement
    write(p, ackarg, 32);

    while(1){
        last_signal = 0;

        while(last_signal==0){
            sigsuspend(&mask); //pause until signal arrives
        }

        if(last_signal == SIGUSR1){
            //print board and write ack
            print_board(mp, mb, n);
            write(p, ackarg, 32); 
        }
        else if(last_signal == SIGUSR2){
            break;
        }
        else{

            printf("Wrong signal recieved\n");
            fflush(stdout);

        }
    }

    //detach and exit
    shmdt(mb);
    shmdt(mp);
    exit(0);
}