#include "shared.h"

// Generates a random allocation request
int generate_allocation_request(const int capacity[], const int held[], int request_out[], int n) {
    int has_request = 0;
    for (int r = 0; r < n; r++) {
        int limit = capacity[r] - held[r];
        if (limit > 3) limit = 3; // Cap individual requests for stability
        request_out[r] = 0;
        if (limit > 0 && rand() % 2) {
            request_out[r] = rand() % (limit + 1);
            if (request_out[r]) has_request = 1;
        }
    }
    return has_request;
}

// Generates a random release request
int generate_release_request(const int held[], int release_out[], int n) {
    int has_release = 0;
    for (int r = 0; r < n; r++) {
        release_out[r] = 0;
        if (held[r] > 0 && rand() % 2) {
            release_out[r] = rand() % (held[r] + 1);
            if (release_out[r]) has_release = 1;
        }
    }
    return has_release;
}

// Prepares to release all currently held resources
void prepare_final_release(int worker_id) {
    for (int r = 0; r < NUM_RESOURCES; r++)
        resources_to_free[worker_id][r] = allocated_resources[worker_id][r];
}

void log_worker_action(int worker_id, const char *action, const int vector[], int n) {
    printf("Worker %2d makes %s request  [", worker_id, action);
    for (int r = 0; r < n; r++)
        printf("%s%2d", r == 0 ? " " : ", ", vector[r]);
    printf(" ]\n");
    fflush(stdout);
}

// Posts a request to the manager and waits for completion
void post_request(int worker_id, RequestType type) {
    int is_allocation = (type == REQ_ALLOCATE);

    pthread_mutex_lock(&RMTX);
    if (is_allocation) {
        pthread_mutex_lock(&WMTX[worker_id]);
        resource_ready_flag[worker_id] = 0;
    }

    pthread_mutex_lock(&AMTX);
    Request_acked[worker_id] = 0;
    request_source_id = worker_id;
    global_request_kind = type;
    pthread_cond_signal(&SCND);

    // Wait for manager to acknowledge processing the request
    while (!Request_acked[worker_id])
        pthread_cond_wait(&ACND, &AMTX);
    pthread_mutex_unlock(&AMTX);
    pthread_mutex_unlock(&RMTX);

    // If it was an allocation, wait until resources are actually granted
    if (is_allocation) {
        while (!resource_ready_flag[worker_id])
            pthread_cond_wait(&WCND[worker_id], &WMTX[worker_id]);
        pthread_mutex_unlock(&WMTX[worker_id]);
    }
}

void *worker_thread_fn(void *arg) {
    int id = *(int *)arg;
    free(arg);

    int ops_completed = 0;
    while (ops_completed < MAX_OPERATIONS) {
        usleep(200000 + rand() % 300001);

        int try_allocate_first = (ops_completed == 0) || (rand() % 3 == 0);
        int message_sent = 0;

        // Randomly decide whether to try allocating or releasing first
        if (try_allocate_first) {
            if (generate_allocation_request(total_cap, allocated_resources[id], pending_requests[id], NUM_RESOURCES)) {
                log_worker_action(id, "allocation", pending_requests[id], NUM_RESOURCES);
                post_request(id, REQ_ALLOCATE);
                message_sent = 1;
            } else if (generate_release_request(allocated_resources[id], resources_to_free[id], NUM_RESOURCES)) {
                log_worker_action(id, "release   ", resources_to_free[id], NUM_RESOURCES);
                post_request(id, REQ_RELEASE);
                message_sent = 1;
            }
        } else {
            if (generate_release_request(allocated_resources[id], resources_to_free[id], NUM_RESOURCES)) {
                log_worker_action(id, "release   ", resources_to_free[id], NUM_RESOURCES);
                post_request(id, REQ_RELEASE);
                message_sent = 1;
            } else if (generate_allocation_request(total_cap, allocated_resources[id], pending_requests[id], NUM_RESOURCES)) {
                log_worker_action(id, "allocation", pending_requests[id], NUM_RESOURCES);
                post_request(id, REQ_ALLOCATE);
                message_sent = 1;
            }
        }

        if (message_sent) ops_completed++;
    }

    // Cleanup: Release everything held
    prepare_final_release(id);
    log_worker_action(id, "release   ", resources_to_free[id], NUM_RESOURCES);
    post_request(id, REQ_RELEASE);

    pthread_mutex_lock(&RMTX);
    worker_states[id] = WORKER_FINISHED;
    num_alive_workers--;
    pthread_mutex_unlock(&RMTX);

    return NULL;
}