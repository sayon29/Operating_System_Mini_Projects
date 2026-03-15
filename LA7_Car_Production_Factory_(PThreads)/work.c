#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <pthread.h>
#include "global.h"

// Function to checks if prereqs are done
int check_prereqs(int type, int p) {
    for (int i = 0; i < num_parts[type]; i++) {
        if (pre[type][p][i] == 1) {
            if (PSTAT[i] == PENDING) return PENDING; 
        }
    }
    return DONE; 
}

void print_worker_info(int w_id, const char* message) {
    for (int i = 0; i < w_id; i++) {
        printf("\t\t");
    }
    printf("%s\n", message);
}

void* worker_thread_func(void* arg) {
    int w = *(int*)arg;

    while (1) {
        // Wait on bop to start
        pthread_barrier_wait(&bop);

        //Exit check
        pthread_mutex_lock(&mtx);
        if (exit_loop == 1) {

            char quit_msg[32];
            sprintf(quit_msg, "Quit");
            print_worker_info(w, quit_msg);

            pthread_mutex_unlock(&mtx);
            break; 
        }
        pthread_mutex_unlock(&mtx);

        int type = current_car_type; 
        
        //Iterate through todo list of worker 
        for (int i=0; i < todo_count[type][w]; i++) {

            int p = todo_list[type][w][i]; 
            pthread_mutex_lock(&mtx);

            // Wait while prerequisites are not finished
            while (!check_prereqs(type, p)) { 

                char wait_msg[32];
                sprintf(wait_msg, "Wait %d", p);
                print_worker_info(w, wait_msg);
                
                WSTAT[w] = WAITING;
                WINFO[w] = p;
                pthread_cond_wait(&cnd[w], &mtx);
                
                print_worker_info(w, "Wake up"); //Print wake up event 
            }

            char part_msg[32];
            sprintf(part_msg, "Part %d", p);
            print_worker_info(w, part_msg); //Print which part is being worked on

            WSTAT[w] = WORKING;
            WINFO[w] = p; 
            PSTAT[p] = DONE; 

            //Wake up other workers who are waiting on this part
            for (int q=0; q<num_parts[type]; q++) {

                if (adj[type][p][q] == 1){ 

                    if (check_prereqs(type, q)) {
                        int v = worker_assignment[type][q];
                        pthread_cond_signal(&cnd[v]);
                    }

                }
            }
            pthread_mutex_unlock(&mtx);
        }

        pthread_mutex_lock(&mtx);

        WSTAT[w] = WORKER_DONE;

        char all_done_msg[32];
        sprintf(all_done_msg, "All Done");
        print_worker_info(w, all_done_msg); 

        pthread_mutex_unlock(&mtx);

        // Wait on eop to end the production of a car
        pthread_barrier_wait(&eop); 
    }

    pthread_exit(NULL); 
}