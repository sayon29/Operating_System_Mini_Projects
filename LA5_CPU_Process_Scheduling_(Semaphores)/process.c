#include "common.h"

static int process_id;
static int bursts[21];

static int burst_index = 0;
static int rem_cpu = 0;
static int rem_io = 0;

static volatile sig_atomic_t interrupted = 0;

//signal handler when timer interrupt occurs for this process
void sigusr1_handler(int sig) {
    interrupted = 1;
}

int get_quantum(int priority) {

    if (priority == 0) return 10;
    if (priority == 1) return 5;
    return 2;
}

//dequeue with locking
int dq() {
    int p;

    P(sem_rq);

    p = rq -> q[rq -> front];
    rq -> front = (rq -> front + 1) % (RQ_SIZE + 1);

    V(sem_rq);

    return p;
}

//dequeue without locking, only to be used when we have already locked rq semaphore
int nolock_dq() {

    int p = rq -> q[rq -> front];
    rq -> front = (rq -> front + 1) % (RQ_SIZE + 1);
    return p;
}

//enqueue with locking
void enq(int index) {

    P(sem_rq);

    rq -> q[rq -> back] = index;
    rq -> back = (rq -> back + 1) % (RQ_SIZE + 1);

    V(sem_rq);
}

//synchronize local time
int sync_time() {

    usleep(DELTA);

    P0(sem_sync);

    P(sem_t);
    int t = timer -> t;
    V(sem_t);

    return t;
}

//schedule the next process to run on the CPU
void schedule_next() {

    P(sem_t);
    P(sem_rq);
    P(sem_pcb);

    //if CPU is not idle, return
    //this is the case where multiple processes may want to schedule next process at the same time
    //only one of them is allowed to schedule the next process
    if(timer -> running != -1) {

        V(sem_pcb);
        V(sem_rq);
        V(sem_t);

        return;
    }

    //if ready queue is empty set CPU to idle
    if (rq -> front == rq -> back) {
        timer -> running = -1;
        timer -> next_int = -1;
        printf("[%d] CPU goes idle\n", timer -> t);
    }
    else {

        //pick next process from ready queue and schedule it on the CPU
        int p = nolock_dq();

        pcb[p].state = RUNNING;
        timer -> running = p;

        int q = get_quantum(pcb[p].priority);
        timer -> next_int = timer->t + q;

        printf("[%d] Process %d: Going from READY to RUNNING with next interrupt time = %d\n", timer -> t, p, timer -> next_int);
    }

    V(sem_pcb);
    V(sem_rq);
    V(sem_t);
}

//function to handle completion of CPU burst
void cpu_burst_completion() {

    P(sem_t);
    timer -> running = -1;
    V(sem_t);

    printf("[%d] Process %d: CPU burst %d complete\n", timer -> t, process_id, burst_index/2);

    burst_index++;

    //exit when all bursts are complete
    if (burst_index >= 21) {

        P(sem_pcb);
        pcb[process_id].state = EXITED;
        V(sem_pcb);

        printf("[%d] Process %d: Exiting\n", timer -> t, process_id);

        schedule_next();
        exit(0);
    }

    //else move to IO burst
    rem_io = bursts[burst_index];
    burst_index++;

    P(sem_pcb);
    pcb[process_id].state = IO;
    V(sem_pcb);

    schedule_next();
}

//function to handle preemption from timer interrupt
void preemption_handler()
{
    interrupted = 0;

    P(sem_t);
    timer -> running = -1;
    V(sem_t);

    printf("[%d] Process %d: Interrupted\n", timer -> t, process_id);

    P(sem_pcb);
    pcb[process_id].state = READY;
    V(sem_pcb);

    enq(process_id); //enqueue the process back to ready queue

    P(sem_t);
    P(sem_rq);
    P(sem_pcb);

    if (!(rq -> front == rq -> back)) {

        int p = nolock_dq(); //get the next process

        //sxchedule the next process on the CPU

        pcb[p].state = RUNNING;
        timer -> running = p;

        int q = get_quantum(pcb[p].priority);
        timer -> next_int = timer -> t + q;

        printf("[%d] Process %d: Context switch to process %d " "with next interrupt time = %d\n", timer -> t, process_id, p, timer -> next_int);

    }

    V(sem_pcb);
    V(sem_rq);
    V(sem_t);
}

int main(int argc, char *argv[]) {

    setbuf(stdout, NULL);
    signal(SIGUSR1, sigusr1_handler);

    get_resources();

    process_id = atoi(argv[1]);
    int priority = atoi(argv[2]);

    for (int i = 0; i < 21; i++) bursts[i] = atoi(argv[3 + i]);

    if (process_id == 0) V(sem_sync); //Start the simulation when the first process is ready

    //Initialize PCB
    P(sem_pcb);
    pcb[process_id].pid = getpid();
    pcb[process_id].priority = priority;
    pcb[process_id].state = READY;
    V(sem_pcb);

    rem_cpu = bursts[0];

    enq(process_id); //enqueue the process to ready queue
    schedule_next();

    while(1) {

        sync_time();

        P(sem_pcb);
        int state = pcb[process_id].state;
        V(sem_pcb);

        //If process is running decrement remaining CPU burst time
        if(state == RUNNING) {

            rem_cpu--;

            //check for timer interrupt and handle preemption if it occurs

            if (interrupted) {
                preemption_handler();
                continue;
            }

            // if CPU burst is complete, move to IO burst
            if (rem_cpu <= 0) {
                cpu_burst_completion();
                continue;
            }

        }

        //If process is in IO decrement remaining IO burst time
        else if (state == IO)
        {
            rem_io--;

            //if IO burst is complete, move to ready queue
            if (rem_io <= 0)
            {
                printf("[%d] Process %d: IO burst %d complete\n", timer -> t, process_id, burst_index/2 - 1);

                P(sem_pcb);
                pcb[process_id].state = READY;
                V(sem_pcb);

                enq(process_id);
                rem_cpu = bursts[burst_index];
                schedule_next();
            }
        }
    }

    return 0;
}