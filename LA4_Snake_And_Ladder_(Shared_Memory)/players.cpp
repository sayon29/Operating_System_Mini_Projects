#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <random>

int dupout;
volatile sig_atomic_t last_signal = 0;

void sig_handler(int sig){
    last_signal = sig;
}

//function to check if someone else is there on a cell
int check(int *mp, int x, int n){
    for(int i=0; i<n; i++){
        if(mp[i]==x) return i;
    }
    return -1;
}

int get_finalpos(int *mb, int curr, int move, int i, int *mp, int n){

    int next = curr + move;

    if(next > 100){
        printf("Player %c stays at: %d ; Cannot move beyond 100\n\n", 'A' + i, curr);
        fflush(stdout);
        return curr;
    }

    //recursively find the destination
    int dest = next;
    while(mb[dest] != 0){
        dest += mb[dest];
    }

    //if a player exists on the destination then current player cannot go
    int y = check(mp, dest, n);
    if(y != -1) { 
        printf("Player %c on next square: %d\nPlayer %c stays at: %d\n\n", 'A' + y, dest, 'A' + i, curr);
        fflush(stdout);
        return curr;
    }

    if(mb[next] == 0){
        printf("Player %c goes from %d to %d\n\n", 'A' + i, curr, next);
    }
    else{
        //recursively go to the destination while printing ladder/snake info
        int temp = next;
        while (mb[temp] != 0) {
            if (mb[temp] > 0) {
                printf("Player %c climbs ladder from %d to %d\n", 'A' + i, temp, temp + mb[temp]);
            } else {
                printf("Player %c rides snake from %d to %d\n", 'A' + i, temp, temp + mb[temp]);
            }
            temp += mb[temp];
            fflush(stdout);
        }
        printf("Player %c goes from %d to %d\n\n", 'A' + i, curr, temp);
    }

    fflush(stdout);
    return dest;
}

//function to roll die (one more roll on a 6 and reset on 3 sixes)
int die_sum(){
    while (1) {
        int sum = 0;
        int six_count = 0;

        while (1) {
            int roll = (rand() % 6) + 1;

            if (roll == 6) {
                six_count++;
                if (six_count == 3) {
                    
                    break;
                }
                sum += 6;
            }
            else {
                sum += roll;
                return sum; 
            }
        }
    }
}

void player(int i, int* mp, int* mb, int n, int bpid){

    srand(getpid());

    sigset_t mask;
    sigemptyset(&mask);

    while(1){

        last_signal = 0;

        while(last_signal==0){
            //pause until signal arrives
            sigsuspend(&mask);
        }

        if(last_signal == SIGUSR1){

            int x = die_sum();
            printf("Player %c rolls %d\n", 'A'+i, x);
            
            if(mp[i] + x == 100){ //Assuming there are no ladders to 100
                //final statements when player reached 100
                mp[n]--; 
                mp[i] = 100;
                printf("Player %c reached 100! \n", 'A'+i);
                printf("Player %c exits with rank %d\n\n", 'A'+i, n-mp[n]);
                fflush(stdout);
                kill(bpid, SIGUSR1); //send signal to board
                exit(0);
            }
            else{
                mp[i] = get_finalpos(mb, mp[i], x, i, mp, n);
                kill(bpid, SIGUSR1); //send signal to board
            }
        }
        else{
            printf("Wrong signal recieved\n");
            fflush(stdout);
        }
    }

}   

int main(int argc, char *argv[]){

    int n = atoi(argv[1]);
    int p = atoi(argv[2]);
    int bpid = atoi(argv[3]);

    int pid = getpid();

    char plpid[32];
    sprintf(plpid, "%d", getpid());

    write(p, plpid, 32);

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

    pid_t child[n];

    for(int i=0; i<n; i++){
        int pid = fork();
        if(pid==0){
            player(i, mp, mb, n, bpid);
            exit(0);
        }
        else{
            child[i] = pid;
        }
    }

    int i=0;

    while(1){

        last_signal = 0;

        while(last_signal==0){
            sigsuspend(&mask);
        }

        if(last_signal == SIGUSR1){
            kill(child[i], SIGUSR1);
            i++;
            i%=n; 
            //if all players exited then continue
            if(mp[n]==0){
                continue;
            }
            //move to next player only if he is in the game
            while(mp[i]==100){
                i++;
                i%=n;
            }
        }
        else if(last_signal == SIGUSR2){
            for(int i=0; i<n; i++){
                if(mp[i]!=100) kill(child[i], SIGKILL);
                waitpid(child[i], NULL, 0);
            }
            break;
        }
        else{
            printf("Wrong signal recieved\n");
            fflush(stdout);
        }
    }

    //detach
    shmdt(mb);
    shmdt(mp);
    exit(0);
}