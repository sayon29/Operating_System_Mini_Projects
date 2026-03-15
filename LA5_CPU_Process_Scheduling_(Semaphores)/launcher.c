#include "common.h"
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_LINE 512

static volatile sig_atomic_t running = 1;

//send sigint to timer and manager when we receive SIGINT
void sigint_handler(int sig) {
    if (timer) {
        kill(timer -> tpid, SIGINT);
        kill(timer -> mpid, SIGINT);
    }
    running = 0;
}

//sync our local time
int sync_time() {

    usleep(DELTA);

    P0(sem_sync);

    P(sem_t);
    int tau = timer -> t;
    V(sem_t);

    return tau;
}

int main() {

    setbuf(stdout, NULL);

    signal(SIGINT, sigint_handler);

    get_resources();

    FILE *fp = fopen("bursts.txt", "r");
    if (!fp) {
        perror("bursts.txt");
        exit(1);
    }

    printf("[0] Launcher Ready\n");

    char line[MAX_LINE];
    int proc_id = 0;
    int child = 0;

    while (running && fgets(line, sizeof(line), fp) && proc_id < MAX_PROC){

        // Parse the input file into arrival time, priority and bursts
        if (line[0] == '-') //break when we see -1 
            break;

        int arr, priority;
        int bursts[21];

        char *tok = strtok(line, " \t\n");
        arr = atoi(tok);

        tok = strtok(NULL, " \t\n");
        priority = atoi(tok);

        for (int i = 0; i < 21; i++) {
            tok = strtok(NULL, " \t\n");
            bursts[i] = atoi(tok);
        }

        // Wait until the arrival time of the process
        int tau = 0;
        while (tau < arr && running) tau = sync_time();

        printf("[%d] Process %d: Arrival with priority = %d\n", arr, proc_id, priority);

        if(fork() == 0) {

            //Make args for execvp
            char id_str[16], prio_str[16];
            char *args[25];

            sprintf(id_str, "%d", proc_id);
            sprintf(prio_str, "%d", priority);

            args[0] = "./process";
            args[1] = id_str;
            args[2] = prio_str;

            static char burst_str[21][16];
            for (int i = 0; i < 21; i++) {
                sprintf(burst_str[i], "%d", bursts[i]);
                args[3 + i] = burst_str[i];
            }

            args[24] = NULL;

            execvp(args[0], args);
            perror("execvp");
            exit(1);
        }

        // Increment the child count and process id for the next process
        child++;
        proc_id++;
    }

    fclose(fp);

    //collect all child processes
    while (child > 0) {
        wait(NULL);
        child--;
    }

    printf("[Launcher] All user processes exited\n");

    //send sigint to timer and manager to exit
    kill(timer -> tpid, SIGINT);
    kill(timer -> mpid, SIGINT);

    detach_resources();

    return 0;
}