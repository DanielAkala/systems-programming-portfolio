#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "semaphore_api.h"

#define NUM_PHILOSOPHERS 5

semaphore_t chopsticks[NUM_PHILOSOPHERS];
semaphore_t room; // countdown semaphore

pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER;

const char* state_str[] = {"THINKING", "HUNGRY", "EATING", "DONE"};
int states[NUM_PHILOSOPHERS];
int eat_counts[NUM_PHILOSOPHERS];
int max_eat = 3;
int eating_now = 0;

int left(int i) { return (i + NUM_PHILOSOPHERS - 1) % NUM_PHILOSOPHERS; }
int right(int i) { return (i + 1) % NUM_PHILOSOPHERS; }

void print_states() {
    pthread_mutex_lock(&print_lock);
    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        printf("P%d %-10s ", i, state_str[states[i]]);
    }
    printf("\n");
    pthread_mutex_unlock(&print_lock);
}

void think(int id) {
    states[id] = 0;
    print_states();
    usleep(100000 + rand() % 100000);
}

void eat(int id) {
    states[id] = 2;
    eat_counts[id]++;
    print_states();
    usleep(150000 + rand() % 100000);
    states[id] = 0;
    print_states();
}

void* philosopher(void* arg) {
    int id = *(int*)arg;
    while (eat_counts[id] < max_eat) {
        think(id);

        pthread_mutex_lock(&state_lock);
        states[id] = 1; // HUNGRY
        print_states();
        pthread_mutex_unlock(&state_lock);

        semaphore_wait(&room); // countdown semaphore

        pthread_mutex_lock(&state_lock);
        while (states[left(id)] == 2 || states[right(id)] == 2 || eating_now >= 2) {
            pthread_mutex_unlock(&state_lock);
            usleep(50000);
            pthread_mutex_lock(&state_lock);
        }
        eating_now++;
        pthread_mutex_unlock(&state_lock);

        semaphore_wait(&chopsticks[id]);
        semaphore_wait(&chopsticks[right(id)]);

        eat(id);

        semaphore_signal(&chopsticks[id]);
        semaphore_signal(&chopsticks[right(id)]);

        pthread_mutex_lock(&state_lock);
        eating_now--;
        pthread_mutex_unlock(&state_lock);

        semaphore_signal(&room);
    }

    pthread_mutex_lock(&state_lock);
    states[id] = 3; // DONE
    print_states();
    pthread_mutex_unlock(&state_lock);
    free(arg);
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc > 1) max_eat = atoi(argv[1]);

    pthread_t threads[NUM_PHILOSOPHERS];
    semaphore_init(&room, NUM_PHILOSOPHERS - 1);

    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        semaphore_init(&chopsticks[i], 1);
        states[i] = 0;
        eat_counts[i] = 0;
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        int* id = malloc(sizeof(int));
        *id = i;
        pthread_create(&threads[i], NULL, philosopher, id);
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        pthread_join(threads[i], NULL);
    }

    printf("✅ All philosophers have finished eating.\n");
    return 0;
}