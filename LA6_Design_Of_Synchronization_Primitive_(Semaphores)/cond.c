#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>

#define MTX 0
#define CND 1

typedef struct{
    int semid;
    int countid;
}CV;

//wait
static inline void P(int semid, int id) {
    struct sembuf op = {id, -1, 0};
    if (semop(semid, &op, 1) == -1) {
        exit(0);
    }
}

//signal
static inline void V(int semid, int id) {
    struct sembuf op = {id, 1, 0};
    if (semop(semid, &op, 1) == -1) {
        exit(0);
    }
}

//signal all remaining waiting processes
static inline void Vx(int semid, int id, int x) {
    struct sembuf op = {id, x, 0};
    if (semop(semid, &op, 1) == -1) {
        exit(0);
    }
}

//create sem, shm for CV
CV cond_create(int token1, int token2, int flag){
    CV cv;
    cv.countid = shmget(token1, sizeof(int), flag);
    cv.semid = semget(token2, 2, flag);
    return cv;
}

//initialize
void cond_init(CV cv){
    semctl(cv.semid, 0, SETVAL, 1); //sem mtx
    semctl(cv.semid, 1, SETVAL, 0); //sem cnd
    int *count = (int *)shmat(cv.countid, NULL, 0);
    *count = 0;
    shmdt(count);
}

//wait on mtx
void cond_lock(CV cv){
    P(cv.semid, MTX);
}

//signal mtx
void cond_unlock(CV cv){
    V(cv.semid, MTX);
}

//wait on cnd
void cond_wait(CV cv){
    int *count = (int *)shmat(cv.countid, NULL, 0);
    (*count)++;
    V(cv.semid, MTX);
    P(cv.semid, CND);
    P(cv.semid, MTX);
    (*count)--;
    shmdt(count);
}

//signal cnd
void cond_signal(CV cv){
    int *count = (int *)shmat(cv.countid, NULL, 0);
    if(*count > 0){
        V(cv.semid, CND);
        (*count)--;
    }
    shmdt(count);
}

//signal all waiting processes on cnd
void cond_broadcast(CV cv){
    int *count = (int *)shmat(cv.countid, NULL, 0);
    if(*count > 0){
        Vx(cv.semid, CND, *count);
    }
    shmdt(count);
}

//remove sem, shm for CV
void cond_destroy(CV cv){
    shmctl(cv.countid, IPC_RMID, NULL);
    semctl(cv.semid, 0, IPC_RMID);
    semctl(cv.semid, 1, IPC_RMID);
}