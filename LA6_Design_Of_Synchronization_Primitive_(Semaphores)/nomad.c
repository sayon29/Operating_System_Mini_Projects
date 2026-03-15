#include"cond.c"
#include<signal.h>

#define MAX_CHILD 100

typedef enum{EMPTY=0, DEMON_INSIDE, NOMAD_INSIDE} STATE;
char *st[3] = {"EMPTY","DEMON_INSIDE","NOMAD_INSIDE"}; //helper for printing state

typedef struct{
    STATE state;
    int dcnt, ncnt;
    int dwcnt, nwcnt;
}H;

H *h;
int n;
pid_t pid[MAX_CHILD];
CV cv;

//signal hanlder in parent process to kill all child processes
void sigparhandler(int sig){
    if(sig == SIGINT || sig == SIGTSTP){

        for(int i=0; i<n; i++){
            kill(pid[i], SIGINT);
            waitpid(pid[i], NULL, 0);
        }

        shmdt(h);
        exit(0);
    }
}

void sigchldhandler(int sig){
    if(sig == SIGINT || sig == SIGTSTP){
        exit(0);
    }
}

void nomad(int i){

    srand(getpid());

    while(1){
        cond_lock(cv);
        printf("Nomad %d arrives ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        while(h->state == DEMON_INSIDE){  //So long as the house is occupied by demons, wait (while loop)
            h->nwcnt++;
            printf("Nomad %d waits (NW_CNT = %d)\n", i, h->nwcnt);
            cond_wait(cv);
            h->nwcnt--;
        }
        h->ncnt++; //Enter the house
        if(h->ncnt == 1){
            h->state = NOMAD_INSIDE; //If this is the first nomad to enter, mark the house as occupied by nomads
            printf("Nomad %d enters [house empty] ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
            if(h->nwcnt>0){
                cond_broadcast(cv); //d if there are other waiting nomads, admit them all through broadcast
            }
        }
        else printf("Nomad %d enters [nomads inside] ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        cond_unlock(cv);

        int time_ms = rand()%500 + 500; //Use the house (delay for a random time in the range 0.5 – 1 second)
        usleep(time_ms*1000);

        cond_lock(cv);
        h->ncnt--; //Leave the house
        if(h->ncnt==0){ //If this is the last nomad to leave, mark the house as empty
            h->state = EMPTY;
            if(h->dwcnt>0){
                cond_broadcast(cv); //if there are waiting demons, wake up all waiting demons
            }
        }
        printf("Nomad %d leaves ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        cond_unlock(cv);

        int time_s = rand()%4 + 1; //Wait for some time (random delay between 1 and 5 seconds) before coming back to the house
        usleep(time_s * 1000 * 1000); 
    }
}

int main(int argc, char* argv[]){

    srand(getpid());

    n = argc > 1 ? atoi(argv[1]) : 10;

    signal(SIGINT, sigparhandler);
    signal(SIGTSTP, sigparhandler);

    cv = cond_create(ftok("/", 'A'), ftok("/", 'B'), 0666);
    int hid = shmget(ftok("/", 'C'), sizeof(H), 0666);
    h = (H *)shmat(hid, NULL, 0);

    for(int i=0; i<n; i++){
        int p_id = fork();
        if(p_id==0){
            signal(SIGINT, sigchldhandler);
            signal(SIGTSTP, sigchldhandler);
            nomad(i);
            exit(0);
        }
        else{
            pid[i] = p_id;
        }
    }

    while(1) pause();
}   