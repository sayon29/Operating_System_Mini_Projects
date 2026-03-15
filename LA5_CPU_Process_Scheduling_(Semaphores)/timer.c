#include "common.h"

static volatile sig_atomic_t running = 1;

//stop running when we receive SIGINT
void sigint_handler(int sig) {
    running = 0;
}

//check if the current time matches the interrupt time for the current process and send SIGUSR1 if it does
void check_curr_proc_interrupt() {

    int pid = -1;

    P(sem_t);

    if (timer -> running != -1 && timer -> t == timer -> next_int) {
        int p = timer -> running;
        pid = pcb[p].pid; //pid is never changed after initialization, so we can read it without locking pcb semaphore
    }

    V(sem_t);

    if (pid > 0) kill(pid, SIGUSR1);
}

//function to tick simulated one ms
void tick_time() {
    usleep(DELTA + DELAY);

    P(sem_sync);
    P(sem_t);

    timer->t++;

    V(sem_t);

    check_curr_proc_interrupt();

    usleep(DELAY); //wait for all processes to sync

    V(sem_sync);
}

int main()
{
    setbuf(stdout, NULL);

    signal(SIGINT, sigint_handler);

    get_resources();

    P(sem_t);
    timer -> tpid = getpid(); //initialize timer pid in shared memory
    V(sem_t);

    P(sem_sync);
    V(sem_sync);

    while (running) tick_time(); //simulate until we stop running

    detach_resources(); //detach shared memory segments
    return 0;
}