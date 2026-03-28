#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

// Maximum limits
#define MAX_WORKERS 64
#define MAX_RESOURCES 64

// State of the worker thread
typedef enum { WORKER_RUNNING, WORKER_FINISHED } WorkerState;

// Type of message sent to the manager
typedef enum { REQ_NONE, REQ_ALLOCATE, REQ_RELEASE, REQ_QUIT } RequestType;

// Global counts
extern int NUM_WORKERS, NUM_RESOURCES, MAX_OPERATIONS;

// Resource tracking
extern int total_cap[MAX_RESOURCES];
extern int available[MAX_RESOURCES];
extern int allocated_resources[MAX_WORKERS][MAX_RESOURCES];
extern int pending_requests[MAX_WORKERS][MAX_RESOURCES];
extern int resources_to_free[MAX_WORKERS][MAX_RESOURCES];

extern WorkerState worker_states[MAX_WORKERS];

// Communication globals
extern int request_source_id, num_alive_workers;
extern RequestType global_request_kind;

// Wait queue for blocked workers
extern int wait_queue[MAX_WORKERS], queue_head, queue_tail;
extern int is_in_wait_queue[MAX_WORKERS];
extern int Request_acked[MAX_WORKERS];
extern int resource_ready_flag[MAX_WORKERS];

// Thread IDs
extern pthread_t manager_tid, worker_tids[MAX_WORKERS], deadlock_tid;

// Synchronization primitives
extern pthread_mutex_t RMTX;              // Protects shared resource arrays
extern pthread_mutex_t SMTX;              // Manager sleep/wake lock
extern pthread_cond_t  SCND;              // Manager condition variable
extern pthread_mutex_t AMTX;              // Acknowledgment lock
extern pthread_cond_t  ACND;              // Acknowledgment condition variable
extern pthread_mutex_t WMTX[MAX_WORKERS]; // Individual worker locks
extern pthread_cond_t  WCND[MAX_WORKERS]; // Individual worker condition variables

// Function prototypes
void print_vector(const char *label, const int vector[], int size);
void print_grant(int worker_id, const int vector[], int size);
void print_wait_queue(void);
int  can_satisfy_request(int worker_id);
void grant_allocation(int worker_id);
void process_release(int worker_id);
void force_flush_resources(int worker_id);
void enqueue_worker(int worker_id);
void drain_wait_queue(void);
void initialize_system(void);
void *manager_thread_fn(void *arg);
void *worker_thread_fn(void *arg);
void *deadlock_detector_fn(void *arg);