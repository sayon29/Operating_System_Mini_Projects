#ifndef GLOBAL_H
#define GLOBAL_H

#include <pthread.h>

#define PENDING 0
#define DONE 1

#define START 0
#define WORKING 1
#define WAITING 2
#define WORKER_DONE 3

#define FOOCAR 0
#define BARCAR 1

#define MAX_PARTS 100
#define MAX_WORKERS 50

// Data structures for car data
extern int num_parts[2];
extern int num_workers[2];
extern int adj[2][MAX_PARTS][MAX_PARTS];         // Ajacency matrix for part dependencies
extern int pre[2][MAX_PARTS][MAX_PARTS];         // Prerequisite graph 
extern int worker_assignment[2][MAX_PARTS];      // Worker assigned to part
extern int todo_list[2][MAX_WORKERS][MAX_PARTS]; // To do list of parts for each worker
extern int todo_count[2][MAX_WORKERS];           // Count of parts in each worker's to-do list

// Status arrays
extern int PSTAT[MAX_PARTS]; 
extern int WSTAT[MAX_WORKERS]; 
extern int WINFO[MAX_WORKERS];

// Synchronization primitives 
extern pthread_mutex_t mtx;                 // Mutex for shared data
extern pthread_barrier_t bop;               // Begin of production barrier
extern pthread_barrier_t eop;               // End of production barrier 
extern pthread_cond_t cnd[MAX_WORKERS];     // Condition variables for workers

extern int current_car_type; 
extern int total_workers;
extern int exit_loop;

void run_manager(int f_orders, int b_orders);
void read_files(char* foo_file, char* bar_file);
void* worker_thread_func(void* arg);

#endif