#include "shared.h"

// Prints which workers currently hold resources
void print_allocation_status(const int deadlocked_mask[]) {
    printf("        Allocation status:");
    int found = 0;
    for (int w = 0; w < NUM_WORKERS; w++) {
        if (!deadlocked_mask[w]) continue;
        int total_held = 0;
        for (int r = 0; r < NUM_RESOURCES; r++) total_held += allocated_resources[w][r];
        if (total_held > 0) { 
            printf(" %d:%d", w, total_held); 
            found = 1; 
        }
    }
    if (!found) printf(" none");
    printf("\n");
    fflush(stdout);
}

// Prints a sequence if it exists
void print_finish_sequence(const int sequence[], int length) {
    printf("        Finish sequence:");
    if (length == 0) printf(" (empty)");
    else for (int i = 0; i < length; i++) printf(" %d", sequence[i]);
    printf("\n");
    fflush(stdout);
}

// Deadlock detection algorithm
int detect_deadlock(int deadlocked_mask[], int safe_sequence[], int *sequence_len) {
    int work[64], finished[64];
    *sequence_len = 0;

    for (int r = 0; r < NUM_RESOURCES; r++) work[r] = available[r];
    for (int w = 0; w < NUM_WORKERS; w++) 
        finished[w] = (worker_states[w] == WORKER_FINISHED) ? 1 : 0;

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int w = 0; w < NUM_WORKERS; w++) {
            if (finished[w]) continue;
            
            int can_finish = 1;
            for (int r = 0; r < NUM_RESOURCES; r++) {
                if (pending_requests[w][r] > work[r]) {
                    can_finish = 0;
                    break;
                }
            }

            if (can_finish) {
                for (int r = 0; r < NUM_RESOURCES; r++) work[r] += allocated_resources[w][r];
                finished[w] = 1;
                safe_sequence[(*sequence_len)++] = w;
                changed = 1;
            }
        }
    }

    int is_deadlocked = 0;
    for (int w = 0; w < NUM_WORKERS; w++) {
        deadlocked_mask[w] = !finished[w];
        if (deadlocked_mask[w]) is_deadlocked = 1;
    }
    return is_deadlocked;
}

// Selects a worker to preempt with most resources held (tie-breaker: lowest ID)
int select_victim(const int deadlocked_mask[]) {
    int victim_id = -1, max_resources = -1;
    for (int w = 0; w < NUM_WORKERS; w++) {
        if (!deadlocked_mask[w] || !is_in_wait_queue[w]) continue;
        int held_count = 0;
        for (int r = 0; r < NUM_RESOURCES; r++) held_count += allocated_resources[w][r];
        if (held_count > max_resources || (held_count == max_resources && w < victim_id)) {
            max_resources = held_count;
            victim_id = w;
        }
    }
    return victim_id;
}

// Forcibly takes resources from a victim
void seize_resources(int victim_id) {
    for (int r = 0; r < NUM_RESOURCES; r++) {
        available[r] += allocated_resources[victim_id][r];
        allocated_resources[victim_id][r] = 0;
    }
}

// Deadlock thread
void *deadlock_detector_fn(void *arg) {
    (void)arg;
    while (1) {
        sleep(1);
        pthread_mutex_lock(&RMTX);

        if (num_alive_workers == 0) {
            if (global_request_kind == REQ_NONE) {
                request_source_id = -1;
                global_request_kind = REQ_QUIT;
                pthread_cond_signal(&SCND);
            }
            pthread_mutex_unlock(&RMTX);
            break;
        }

        while (1) {
            int deadlocked_mask[64], sequence[64], seq_len = 0;
            printf("        Deadlock detection in progress\n");
            fflush(stdout);

            if (!detect_deadlock(deadlocked_mask, sequence, &seq_len)) {
                print_finish_sequence(sequence, seq_len);
                printf("        No deadlock detected\n");
                fflush(stdout);
                break;
            }

            print_finish_sequence(sequence, seq_len);
            printf("        Deadlock detected\n");
            fflush(stdout);
            print_allocation_status(deadlocked_mask);

            int victim_id = select_victim(deadlocked_mask);
            if (victim_id < 0) break;

            int total_seized = 0;
            for (int r = 0; r < NUM_RESOURCES; r++) total_seized += allocated_resources[victim_id][r];
            printf("        Preempting resources from worker %2d with %2d resources\n", victim_id, total_seized);
            fflush(stdout);

            seize_resources(victim_id);
            drain_wait_queue();
        }

        pthread_mutex_unlock(&RMTX);
    }
    return NULL;
}