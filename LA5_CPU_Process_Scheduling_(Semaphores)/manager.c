#include "common.h"

void init_resources() {
    resources(IPC_CREAT | 0666);
}

void del_resources() {
    
    shmctl(rqid, IPC_RMID, NULL);
    shmctl(pcbid, IPC_RMID, NULL);
    shmctl(timerid, IPC_RMID, NULL);

    semctl(sem_rq, 0, IPC_RMID);
    semctl(sem_pcb, 0, IPC_RMID);
    semctl(sem_t, 0, IPC_RMID);
    semctl(sem_sync, 0, IPC_RMID);

}

void sigint_handler(int sig) {
    detach_resources();
    del_resources();
    exit(0);
}

//initialize semaphores
void init_sem() {
    semctl(sem_rq, 0, SETVAL, 1);
    semctl(sem_pcb, 0, SETVAL, 1);
    semctl(sem_t, 0, SETVAL, 1);
    semctl(sem_sync, 0, SETVAL, 0);
}

//initialize shared memory segments
void init_shm() {

    rq->front = 0;
    rq->back  = 0;

    for (int i = 0; i < MAX_PROC; i++) {
        pcb[i].pid = -1;
        pcb[i].priority = -1;
        pcb[i].state = EXITED;
    }

    timer->t = 0;
    timer->running = -1;
    timer->next_int = -1;
    timer->mpid = getpid();
    timer->tpid = -1;
}

int main() {

    setbuf(stdout, NULL);
    signal(SIGINT, sigint_handler);

    init_resources();

    init_shm();
    init_sem();

    while(1) pause(); //wait for SIGINT to exit
    return 0;
}