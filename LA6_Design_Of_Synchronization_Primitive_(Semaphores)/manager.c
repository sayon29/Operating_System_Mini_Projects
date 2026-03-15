#include"cond.c"
#include<string.h>

typedef enum{EMPTY=0, DEMON_INSIDE, NOMAD_INSIDE} STATE;

typedef struct{
    STATE state;
    int dcnt, ncnt;
    int dwcnt, nwcnt;
}H;

int main(){

    //creat shm H and CV
    CV cv = cond_create(ftok("/", 'A'), ftok("/", 'B'), 0666|IPC_CREAT);
    int hid = shmget(ftok("/", 'C'), sizeof(H), 0666|IPC_CREAT);

    cond_init(cv); //initialize CV

    //initialize h
    H *h = (H *)shmat(hid, NULL, 0);
    h->state = EMPTY;
    h->dcnt = 0;
    h->ncnt = 0;
    h->dwcnt = 0;
    h->nwcnt = 0;
    
    //wait for user input to quit
    printf("Enter q to quit: ");
    char input[64];
    while(1){   
        scanf("%s", input);
        if(strncmp(input, "q", 1)==0){
            break;
        }
        else{
            printf("Wrong input, Enter q to quit: ");
        }
    }

    //detach and remove shared resources
    shmdt(h);
    shmctl(hid, IPC_RMID, NULL);
    cond_destroy(cv);

    printf("Shared Resources Removed, Exiting\n");
}