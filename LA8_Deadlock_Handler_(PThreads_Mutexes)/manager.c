#include "shared.h"
#include "shared.c"
#include "workers.c"
#include "dlhandler.c"

void print_vector(const char *label, const int vector[], int n) {
    printf("%28s = [", label);
    for (int i = 0; i < n; i++)
        printf("%s%2d", i == 0 ? " " : ", ", vector[i]);
    printf(" ]\n");
    fflush(stdout);
}

void print_grant(int worker_id, const int vector[], int n) {
    printf("Worker %2d granted pending request   [", worker_id);
    for (int i = 0; i < n; i++)
        printf("%s%2d", i == 0 ? " " : ", ", vector[i]);
    printf(" ]\n");
    fflush(stdout);
}

void print_wait_queue(void) {
    if (queue_tail == queue_head) return;
    printf("        Workers waiting: (");
    for (int i = queue_head; i < queue_tail; i++)
        printf("%s%2d", i == queue_head ? " " : ", ", wait_queue[i]);
    printf(" )\n");
    fflush(stdout);
}

// Check if a worker's pending request can be satisfied by current pool
int can_satisfy_request(int worker_id) {
    for (int r = 0; r < NUM_RESOURCES; r++)
        if (pending_requests[worker_id][r] > available[r]) return 0;
    return 1;
}

void grant_allocation(int worker_id) {
    for (int r = 0; r < NUM_RESOURCES; r++) {
        available[r] -= pending_requests[worker_id][r];
        allocated_resources[worker_id][r] += pending_requests[worker_id][r];
        pending_requests[worker_id][r] = 0;
    }
}

void process_release(int worker_id) {
    for (int r = 0; r < NUM_RESOURCES; r++) {
        available[r] += resources_to_free[worker_id][r];
        allocated_resources[worker_id][r] -= resources_to_free[worker_id][r];
        resources_to_free[worker_id][r] = 0;
    }
}

void enqueue_worker(int worker_id) {
    if (is_in_wait_queue[worker_id]) return;
    wait_queue[queue_tail++] = worker_id;
    is_in_wait_queue[worker_id] = 1;
}

// Attempts to satisfy blocked requests after resources are freed
void drain_wait_queue(void) {
    int i = queue_head;
    while (i < queue_tail) {
        int worker_id = wait_queue[i];
        if (can_satisfy_request(worker_id)) {
            int request_snapshot[64];
            for (int r = 0; r < NUM_RESOURCES; r++) 
                request_snapshot[r] = pending_requests[worker_id][r];
            
            grant_allocation(worker_id);
            is_in_wait_queue[worker_id] = 0;
            
            print_grant(worker_id, request_snapshot, NUM_RESOURCES);
            print_vector("AVAILABLE", available, NUM_RESOURCES);
            
            pthread_mutex_lock(&WMTX[worker_id]);
            resource_ready_flag[worker_id] = 1;
            pthread_cond_signal(&WCND[worker_id]);
            pthread_mutex_unlock(&WMTX[worker_id]);
            
            // Shift queue elements left
            for (int k = i; k < queue_tail - 1; k++) 
                wait_queue[k] = wait_queue[k + 1];
            queue_tail--;
            continue;
        }
        i++;
    }
    if (queue_head == queue_tail) queue_head = queue_tail = 0;
}

void initialize() {
    srand((unsigned int)time(NULL));
    request_source_id = -1;
    global_request_kind = REQ_NONE;
    num_alive_workers = NUM_WORKERS;
    queue_head = queue_tail = 0;

    for (int r = 0; r < NUM_RESOURCES; r++) {
        total_cap[r] = 8 + rand() % 25;
        available[r] = total_cap[r];
    }
    print_vector("TOTAL", total_cap, NUM_RESOURCES);

    for (int w = 0; w < NUM_WORKERS; w++) {
        worker_states[w] = WORKER_RUNNING;
        is_in_wait_queue[w] = Request_acked[w] = resource_ready_flag[w] = 0;
        for (int r = 0; r < NUM_RESOURCES; r++)
            allocated_resources[w][r] = pending_requests[w][r] = resources_to_free[w][r] = 0;
    }

    pthread_mutex_init(&RMTX, NULL);
    pthread_mutex_init(&SMTX, NULL);
    pthread_cond_init(&SCND, NULL);
    pthread_mutex_init(&AMTX, NULL);
    pthread_cond_init(&ACND, NULL);
    for (int w = 0; w < NUM_WORKERS; w++) {
        pthread_mutex_init(&WMTX[w], NULL);
        pthread_cond_init(&WCND[w], NULL);
    }
}

void *manager_thread_fn(void *arg) {
    (void)arg;
    pthread_create(&deadlock_tid, NULL, deadlock_detector_fn, NULL);

    for (int w = 0; w < NUM_WORKERS; w++) {
        int *id = malloc(sizeof(int));
        *id = w;
        pthread_create(&worker_tids[w], NULL, worker_thread_fn, id);
    }

    pthread_mutex_lock(&SMTX);
    while (1) {
        // Wait for a request or quit signal
        while (global_request_kind == REQ_NONE)
            pthread_cond_wait(&SCND, &SMTX);

        int worker_id = request_source_id;
        RequestType kind = global_request_kind;

        if (kind == REQ_RELEASE && worker_id >= 0) {
            process_release(worker_id);
            print_vector("AVAILABLE", available, NUM_RESOURCES);
            print_wait_queue();
            drain_wait_queue();
        } 
        else if (kind == REQ_ALLOCATE && worker_id >= 0) {
            if (can_satisfy_request(worker_id)) {
                grant_allocation(worker_id);
                printf("Worker %2d granted request\n", worker_id);
                fflush(stdout);
                print_vector("AVAILABLE", available, NUM_RESOURCES);
            } else {
                printf("Worker %2d has to wait\n", worker_id);
                fflush(stdout);
                enqueue_worker(worker_id);
                print_wait_queue();
            }
        }

        // Reset global request state
        request_source_id = -1;
        global_request_kind = REQ_NONE;

        // Acknowledge worker that request was handled
        if (worker_id >= 0) {
            pthread_mutex_lock(&AMTX);
            Request_acked[worker_id] = 1;
            pthread_cond_signal(&ACND);
            pthread_mutex_unlock(&AMTX);
        }

        // Signal worker if allocation was immediate
        if (kind == REQ_ALLOCATE && worker_id >= 0 && !is_in_wait_queue[worker_id]) {
            pthread_mutex_lock(&WMTX[worker_id]);
            resource_ready_flag[worker_id] = 1;
            pthread_cond_signal(&WCND[worker_id]);
            pthread_mutex_unlock(&WMTX[worker_id]);
        }

        if (kind == REQ_QUIT) break;
    }
    pthread_mutex_unlock(&SMTX);

    for (int w = 0; w < NUM_WORKERS; w++) pthread_join(worker_tids[w], NULL);
    pthread_join(deadlock_tid, NULL);
    return NULL;
}

int main(int argc, char *argv[]) {
    NUM_RESOURCES = 6; NUM_WORKERS = 12; MAX_OPERATIONS = 20;
    if (argc == 4) {
        NUM_RESOURCES = atoi(argv[1]);
        NUM_WORKERS   = atoi(argv[2]);
        MAX_OPERATIONS = atoi(argv[3]);
    }
    else{
        printf("Usage: %s <num_resources> <num_workers> <max_operations>\n", argv[0]);
        printf("Using default values: num_resources=6, num_workers=12, max_operations=20\n");
    }

    initialize();
    pthread_create(&manager_tid, NULL, manager_thread_fn, NULL);
    pthread_join(manager_tid, NULL);

    // Cleanup
    pthread_mutex_destroy(&RMTX);
    pthread_mutex_destroy(&SMTX);
    pthread_cond_destroy(&SCND);
    pthread_mutex_destroy(&AMTX);
    pthread_cond_destroy(&ACND);
    for (int w = 0; w < NUM_WORKERS; w++) {
        pthread_mutex_destroy(&WMTX[w]);
        pthread_cond_destroy(&WCND[w]);
    }
    return 0;

    printf("Manager thread exiting, all workers finished\n");
}