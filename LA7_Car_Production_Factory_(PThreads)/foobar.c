#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "global.h"

int main(int argc, char *argv[]) {

    // Usage: ./manufacture <f_orders> <b_orders> <foo_file> <bar_file>
    if (argc < 5) {
        fprintf(stderr, "Usage: %s <f_orders> <b_orders> <foo_file> <bar_file>\n", argv[0]);
        return 1;
    }

    int f_orders = atoi(argv[1]);
    int b_orders = atoi(argv[2]);
    char *foo_file = argv[3];
    char *bar_file = argv[4];

    // Read input files
    read_files(foo_file, bar_file);

    //Initialize Synchronization Primitives

    // Mutex initialization
    if (pthread_mutex_init(&mtx, NULL) != 0) {
        perror("Mutex init failed");
        return 1;
    }

    // Barrier initialization
    pthread_barrier_init(&bop, NULL, total_workers + 1);
    pthread_barrier_init(&eop, NULL, total_workers + 1);

    // Condition Variable initialization
    for (int i = 0; i < total_workers; i++) {
        pthread_cond_init(&cnd[i], NULL);
    }

    // Start the manager
    run_manager(f_orders, b_orders);

    // Cleanup
    pthread_mutex_destroy(&mtx);
    pthread_barrier_destroy(&bop);
    pthread_barrier_destroy(&eop);
    for (int i = 0; i < total_workers; i++) {
        pthread_cond_destroy(&cnd[i]);
    }

    return 0;
}