#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>

#define MAX_PROCESSES 10
#define MAX_RESOURCES 10

int n_processes, n_resources;
int available[MAX_RESOURCES];
int max[MAX_PROCESSES][MAX_RESOURCES];
int allocation[MAX_PROCESSES][MAX_RESOURCES];
int need[MAX_PROCESSES][MAX_RESOURCES];
int total_requests = 0;
int granted_requests = 0;
int denied_requests = 0;

pthread_mutex_t mutex;

void print_state() {
    printf("Bank: ");
    for (int j = 0; j < n_resources; j++) printf("%d ", available[j]);
    printf("\nProcesses:\nPID   MAX      ALLOC    NEED\n");
    for (int i = 0; i < n_processes; i++) {
        printf("P%d    ", i);
        for (int j = 0; j < n_resources; j++) printf("%d ", max[i][j]);
        printf("   ");
        for (int j = 0; j < n_resources; j++) printf("%d ", allocation[i][j]);
        printf("   ");
        for (int j = 0; j < n_resources; j++) printf("%d ", need[i][j]);
        printf("\n");
    }
    printf("\n");
}

bool is_safe() {
    int work[MAX_RESOURCES];
    bool finish[MAX_PROCESSES] = {false};

    memcpy(work, available, sizeof(work));

    while (1) {
        bool progress = false;
        for (int i = 0; i < n_processes; i++) {
            if (!finish[i]) {
                bool can_finish = true;
                for (int j = 0; j < n_resources; j++) {
                    if (need[i][j] > work[j]) {
                        can_finish = false;
                        break;
                    }
                }
                if (can_finish) {
                    for (int j = 0; j < n_resources; j++) {
                        work[j] += allocation[i][j];
                    }
                    finish[i] = true;
                    progress = true;
                }
            }
        }
        if (!progress) break;
    }

    for (int i = 0; i < n_processes; i++) {
        if (!finish[i]) return false;
    }
    return true;
}

bool request_resources(int pid, int req[]) {
    pthread_mutex_lock(&mutex);

    for (int j = 0; j < n_resources; j++) {
        if (req[j] > need[pid][j] || req[j] > available[j]) {
            total_requests++;
            denied_requests++;
            pthread_mutex_unlock(&mutex);
            return false;
        }
    }

    for (int j = 0; j < n_resources; j++) {
        available[j] -= req[j];
        allocation[pid][j] += req[j];
        need[pid][j] -= req[j];
    }

    if (is_safe()) {
        total_requests++;
        granted_requests++;
        pthread_mutex_unlock(&mutex);
        return true;
    } else {
        // Rollback
        for (int j = 0; j < n_resources; j++) {
            available[j] += req[j];
            allocation[pid][j] -= req[j];
            need[pid][j] += req[j];
        }
        total_requests++;
        denied_requests++;
        pthread_mutex_unlock(&mutex);
        return false;
    }
}

void *process_thread(void *arg) {
    int pid = *(int *)arg;
    free(arg);

    int retries = 0;
    const int MAX_RETRIES = 20;  // Stop trying after 20 consecutive denied requests

    while (retries < MAX_RETRIES) {
        sleep(rand() % 3 + 1); // random sleep between 1 and 3 seconds

        int req[MAX_RESOURCES];
        bool done = true;

        pthread_mutex_lock(&mutex);
        for (int j = 0; j < n_resources; j++) {
            if (need[pid][j] > 0) {
                done = false;
                req[j] = rand() % (need[pid][j] + 1);
            } else {
                req[j] = 0;
            }
        }
        pthread_mutex_unlock(&mutex);

        if (done) {
            break; // This process has completed all its needs!
        }

        printf("P%d requests", pid);
        for (int j = 0; j < n_resources; j++) printf(" %d", req[j]);

        bool granted = request_resources(pid, req);
        printf(": request %s.\n", granted ? "granted" : "denied");

        pthread_mutex_lock(&mutex);
        print_state();
        pthread_mutex_unlock(&mutex);

        if (!granted) {
            retries++; // If request denied, increment retry count
        } else {
            retries = 0; // Reset retries if any request is granted
        }
    }

    pthread_mutex_lock(&mutex);
    printf("P%d has finished or given up after too many retries.\n", pid);
    for (int j = 0; j < n_resources; j++) {
        available[j] += allocation[pid][j];
        allocation[pid][j] = 0;
    }
    pthread_mutex_unlock(&mutex);

    return NULL;
}


void read_input(const char *filename) {
    FILE *file = fopen(filename, "r");
    fscanf(file, "%d %d", &n_processes, &n_resources);
    for (int j = 0; j < n_resources; j++) fscanf(file, "%d", &available[j]);

    for (int i = 0; i < n_processes; i++) {
        for (int j = 0; j < n_resources; j++) fscanf(file, "%d", &max[i][j]);
        for (int j = 0; j < n_resources; j++) fscanf(file, "%d", &allocation[i][j]);
        for (int j = 0; j < n_resources; j++) fscanf(file, "%d", &need[i][j]);
    }

    fclose(file);
}

int main() {
    srand(time(NULL));
    pthread_mutex_init(&mutex, NULL);

    read_input("input.txt");

    if (!is_safe()) {
        printf("Initial state is deadlocked.\n");
        print_state();
        return 1;
    }

    pthread_t threads[MAX_PROCESSES];

    for (int i = 0; i < n_processes; i++) {
        int *pid = malloc(sizeof(int));
        *pid = i;
        pthread_create(&threads[i], NULL, process_thread, pid);
    }

    for (int i = 0; i < n_processes; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Simulation complete. Final state:\n");
    print_state();

    printf("Total requests: %d\n", total_requests);
    printf("Granted requests: %d\n", granted_requests);
    printf("Denied requests: %d\n", denied_requests);

    pthread_mutex_destroy(&mutex);
    return 0;
}