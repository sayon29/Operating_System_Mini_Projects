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

void demon(int i){

    srand(getpid());

    while(1){
        cond_lock(cv); //lock mtx
        printf("Demon %d arrives ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        while(h->state == NOMAD_INSIDE){ //So long as the house is occupied by nomads, wait (in while)
            h->dwcnt++;
            printf("Demon %d waits (DW_CNT = %d)\n", i, h->dwcnt);
            cond_wait(cv);
            h->dwcnt--;
        }
        h->dcnt++; //Enter the house
        if(h->dcnt == 1){ //If this is the first demon to enter, mark the house as occupied by demons
            h->state = DEMON_INSIDE;
            printf("Demon %d enters [house empty] ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        }
        else printf("Demon %d enters [demons inside] ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        cond_unlock(cv);

        int time_ms = rand()%500 + 500; //Use the house (delay for a random time in the range 0.5 – 1 second).
        usleep(time_ms*1000);

        cond_lock(cv);
        h->dcnt--; //Leave the house
        if(h->dcnt==0){
            h->state = EMPTY; //If this is the last demon to leave, mark the house as empty
            if(h->nwcnt>0){ // if there is any waiting nomad, wake up a single waiting nomad
                cond_signal(cv);
            }
        }
        printf("Demon %d leaves ( D_CNT = %d, N_CNT = %d, STATE = %s )\n", i, h->dcnt, h->ncnt, st[h->state]);
        cond_unlock(cv);

        int time_s = rand()%4 + 1; //Wait for some time (random delay between 1 and 5 seconds) before coming back to the house.
        usleep(time_s * 1000 * 1000); 
    }

}

int main(int argc, char* argv[]){

    srand(getpid());

    n = argc > 1 ? atoi(argv[1]) : 10;

    signal(SIGINT, sigparhandler);
    signal(SIGTSTP, sigparhandler);

    //initialize shm H and CV
    cv = cond_create(ftok("/", 'A'), ftok("/", 'B'), 0666);
    int hid = shmget(ftok("/", 'C'), sizeof(H), 0666);
    h = (H *)shmat(hid, NULL, 0);

    for(int i=0; i<n; i++){
        int p_id = fork();
        if(p_id==0){
            signal(SIGINT, sigchldhandler);
            signal(SIGTSTP, sigchldhandler);
            demon(i);
            exit(0);
        }
        else{
            pid[i] = p_id;
        }
    }

    while(1) pause(); //wait for sigint or sigtstp from user
}   