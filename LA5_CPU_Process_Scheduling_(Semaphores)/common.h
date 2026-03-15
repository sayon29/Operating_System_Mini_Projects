#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define MAX_PROC 100
#define RQ_SIZE  100
#define DELTA 25000   // 25 ms
#define DELAY 5000    // 5 ms

typedef enum {
    READY = 0,
    RUNNING,
    IO,
    EXITED
} state;

typedef struct {
    int q[RQ_SIZE + 1];
    int front;
    int back;
} RQ;

typedef struct {
    int pid;        
    int priority;   // 0,1,2 
    int state;     
} PCB;

typedef struct {
    int t;                
    int running;           // current process index
    int next_int;          // next timer interrupt time
    int mpid;
    int tpid;
} TIMER_INFO;

RQ *rq = NULL;
PCB *pcb = NULL;
TIMER_INFO *timer = NULL;

int rqid, pcbid, timerid;
int sem_rq, sem_pcb, sem_t, sem_sync;

void resources(int flag) {

    //Shared Memory Segments

    rqid = shmget(ftok("/", 'A'), sizeof(RQ), flag);
    rq = (RQ *)shmat(rqid, NULL, 0);

    pcbid = shmget(ftok("/", 'B'), sizeof(PCB) * MAX_PROC, flag);
    pcb = (PCB *)shmat(pcbid, NULL, 0);

    timerid = shmget(ftok("/", 'C'), sizeof(TIMER_INFO), flag);
    timer = (TIMER_INFO *)shmat(timerid, NULL, 0);

    // Semaphores
    
    sem_rq   = semget(ftok("/", 'D'), 1, flag);
    sem_pcb  = semget(ftok("/", 'E'), 1, flag);
    sem_t    = semget(ftok("/", 'F'), 1, flag);
    sem_sync = semget(ftok("/", 'G'), 1, flag);

    if (sem_rq < 0 || sem_pcb < 0 || sem_t < 0 || sem_sync < 0 || rqid < 0 || pcbid < 0 || timerid < 0) {
        perror("resource error");
        exit(1);
    }
}

void get_resources() {
    resources(0666);
}

void detach_resources() {
    shmdt(rq);
    shmdt(pcb);
    shmdt(timer);
}

static inline void P(int semid) {
    struct sembuf op = {0, -1, 0};
    semop(semid, &op, 1);
}

static inline void V(int semid) {
    struct sembuf op = {0, 1, 0};
    semop(semid, &op, 1);
}

// wait until semaphore value becomes 0
static inline void P0(int semid) {
    struct sembuf op = {0, 0, 0};
    semop(semid, &op, 1);
}