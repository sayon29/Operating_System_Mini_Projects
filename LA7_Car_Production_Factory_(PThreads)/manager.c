#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "global.h"

int num_parts[2], num_workers[2];
int adj[2][MAX_PARTS][MAX_PARTS], pre[2][MAX_PARTS][MAX_PARTS];
int worker_assignment[2][MAX_PARTS];
int todo_list[2][MAX_WORKERS][MAX_PARTS];
int todo_count[2][MAX_WORKERS];
int PSTAT[MAX_PARTS], WSTAT[MAX_WORKERS], WINFO[MAX_WORKERS];

pthread_mutex_t mtx;
pthread_barrier_t bop, eop;
pthread_cond_t cnd[MAX_WORKERS];

int current_car_type;
int total_workers = 0;
int exit_loop = 0;

#include <stdio.h>
#include "global.h"

void print_graph(int type) {

    printf("+++ %s\n\n", (type == FOOCAR ? "Foocar" : "Barcar"));
 
    printf("Dependencies\n");
    for (int i = 0; i < num_parts[type]; i++) {
        printf("  %2d ->", i);
        for (int j = 0; j < num_parts[type]; j++) {
            if (adj[type][i][j] == 1) {
                printf(" %2d", j);
            }
        }
        printf("\n");
    }
    printf("\n");

    printf("Prerequisites\n");
    for (int i = 0; i < num_parts[type]; i++) {
        printf("  %2d <-", i);
        for (int j = 0; j < num_parts[type]; j++) {
            if (pre[type][i][j] == 1) {
                printf(" %2d", j);
            }
        }
        printf("\n");
    }
    printf("\n");

    printf("Worker assignment\n");
    for (int w = 0; w < num_workers[type]; w++) {
        printf("  %d :", w);
        for (int i = 0; i < todo_count[type][w]; i++) {
            printf(" %2d", todo_list[type][w][i]);
        }
        printf("\n");
    }
    printf("\n");
}

void read_files(char* foo_file, char* bar_file){

    char* files[2] = {foo_file, bar_file};

    for (int t=0; t<2; t++) {
        FILE* fp = fopen(files[t], "r");
        if (!fp) { 
            fprintf(stderr, "Error: Could not open file %s\n", files[t]); 
            exit(1); 
        }

        fscanf(fp, "%d %d", &num_parts[t], &num_workers[t]);
        if (num_workers[t] > total_workers) total_workers = num_workers[t]; 

        for (int i=0; i < num_parts[t]; i++) {
            int p, w, dep;
            fscanf(fp, "%d %d", &p, &w);
            worker_assignment[t][p] = w; 
            todo_list[t][w][todo_count[t][w]++] = p; 

            // Build adj and prereq 
            while (fscanf(fp, "%d", &dep) && dep != -1) {
                adj[t][p][dep] = 1; 
                pre[t][dep][p] = 1;
            }
        }
        fclose(fp);
    }
}

void print_dash(int total_workers){
    printf("\n");
    for (int i = 0; i < total_workers; i++) {
        printf("----------------");
    }
    printf("\n");
}

void run_manager(int f_orders, int b_orders) {

    printf("\n\n");

    print_graph(FOOCAR);
    print_graph(BARCAR);

    int total_cars = f_orders + b_orders;
    int f_done = 0, b_done = 0;

    // Create M worker threads
    pthread_t threads[MAX_WORKERS];
    int w_ids[MAX_WORKERS]; //ids to pass to threads

    for (int i=0; i<total_workers; i++) {
        w_ids[i] = i;
        pthread_create(&threads[i], NULL, worker_thread_func, &w_ids[i]);
    }

    //Production loop
    for (int i = 0; i < total_cars; i++) {

        pthread_mutex_lock(&mtx);
        
        // Alternate between foocar and barcar
        if ((f_done < f_orders && i % 2 == 0) || b_done == b_orders) {
            current_car_type = FOOCAR;
            f_done++;
            printf("\n\n+++ Production of a foocar %d starting\n\n", f_done);
        } else {
            current_car_type = BARCAR;
            b_done++;
            printf("\n\n+++ Production of a barcar %d starting\n\n", b_done);
        }

        // Initialize part and worker status
        for (int p = 0; p < num_parts[current_car_type]; p++) PSTAT[p] = PENDING;
        for (int w = 0; w < total_workers; w++) WSTAT[w] = START;

        pthread_mutex_unlock(&mtx);

        //Print formatted table header
        for (int i = 0; i < total_workers; i++) {
            printf("WORKER %d\t", i);
        }
        
        print_dash(total_workers);

        pthread_barrier_wait(&bop); // Wait on barrier bop

        pthread_barrier_wait(&eop); //Wait on barrier eop

    }

    // make exit_loop = 1 so that workers can exit their loop
    pthread_mutex_lock(&mtx);
    exit_loop = 1;
    pthread_mutex_unlock(&mtx);

    printf("\n\n+++ All productions completed\n\n");
    for (int i = 0; i < total_workers; i++) {
        printf("WORKER %d\t", i);
    }
    print_dash(total_workers);
    
    // Final barrier to let workers exit
    pthread_barrier_wait(&bop);


    // Join worker threads
    for (int i = 0; i < total_workers; i++) {
        pthread_join(threads[i], NULL); 
    } 

    printf("\n\n+++ Manager exiting\n\n");
}