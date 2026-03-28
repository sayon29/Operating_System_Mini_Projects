#include "shared.h"

int NUM_WORKERS, NUM_RESOURCES, MAX_OPERATIONS;

int total_cap[MAX_RESOURCES];
int available[MAX_RESOURCES];
int allocated_resources[MAX_WORKERS][MAX_RESOURCES];
int pending_requests[MAX_WORKERS][MAX_RESOURCES];
int resources_to_free[MAX_WORKERS][MAX_RESOURCES];

WorkerState worker_states[MAX_WORKERS];

int request_source_id, num_alive_workers;
RequestType global_request_kind;

int wait_queue[MAX_WORKERS], queue_head = 0, queue_tail = 0;
int is_in_wait_queue[MAX_WORKERS];
int Request_acked[MAX_WORKERS];
int resource_ready_flag[MAX_WORKERS];

pthread_t manager_tid, worker_tids[MAX_WORKERS], deadlock_tid;

pthread_mutex_t RMTX;
pthread_mutex_t SMTX;
pthread_cond_t  SCND;
pthread_mutex_t AMTX;
pthread_cond_t  ACND;
pthread_mutex_t WMTX[MAX_WORKERS];
pthread_cond_t  WCND[MAX_WORKERS];