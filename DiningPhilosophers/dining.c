/*#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_PHILOSOPHERS 5

pthread_mutex_t chopsticks[NUM_PHILOSOPHERS];

void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left = id;
    int right = (id + 1) % NUM_PHILOSOPHERS;

    while (1) {
        printf("Philosopher %d is thinking.\n", id);
        sleep(1);

        if (id % 2 == 0) {
            pthread_mutex_lock(&chopsticks[left]);
            pthread_mutex_lock(&chopsticks[right]);
        } else {
            pthread_mutex_lock(&chopsticks[right]);
            pthread_mutex_lock(&chopsticks[left]);
        }

        printf("Philosopher %d is eating.\n", id);
        sleep(1);

        pthread_mutex_unlock(&chopsticks[left]);
        pthread_mutex_unlock(&chopsticks[right]);

        printf("Philosopher %d finished eating.\n", id);
    }

    return NULL;
}

int main() {
    pthread_t philosophers[NUM_PHILOSOPHERS];
    int ids[NUM_PHILOSOPHERS];

    // Initialize chopsticks
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_mutex_init(&chopsticks[i], NULL);
    }

    // Create philosopher threads
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        ids[i] = i;
        pthread_create(&philosophers[i], NULL, philosopher, &ids[i]);
    }

    // Join threads (never happens in this infinite loop)
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_join(philosophers[i], NULL);
    }

    return 0;
}*/

/*
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define NUM_PHILOSOPHERS 5

sem_t chopsticks[NUM_PHILOSOPHERS];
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
    states[id] = 0;  // THINKING
    print_states();
    usleep(100000 + rand() % 100000);  // 0.1–0.2 sec
}

void eat(int id) {
    states[id] = 2;  // EATING
    eat_counts[id]++;
    print_states();
    usleep(150000 + rand() % 100000);  // 0.15–0.25 sec
    states[id] = 0;  // THINKING again after eating
    print_states();
}

void* philosopher(void* arg) {
    int id = *(int*)arg;
    while (eat_counts[id] < max_eat) {
        think(id);

        pthread_mutex_lock(&state_lock);
        states[id] = 1;  // HUNGRY
        print_states();

        // Wait until neighbors are not eating and fewer than 2 are eating
        while (states[left(id)] == 2 || states[right(id)] == 2 || eating_now >= 2) {
            pthread_mutex_unlock(&state_lock);
            usleep(50000);  // retry after short delay
            pthread_mutex_lock(&state_lock);
        }

        eating_now++;
        pthread_mutex_unlock(&state_lock);

        // Pick up chopsticks (weirdo picks up right first)
        if (id == 0) {
            sem_wait(&chopsticks[right(id)]);
            sem_wait(&chopsticks[id]);
        } else {
            sem_wait(&chopsticks[id]);
            sem_wait(&chopsticks[right(id)]);
        }

        eat(id);

        sem_post(&chopsticks[id]);
        sem_post(&chopsticks[right(id)]);

        pthread_mutex_lock(&state_lock);
        eating_now--;
        pthread_mutex_unlock(&state_lock);
    }

    states[id] = 3;  // DONE
    print_states();
    free(arg);
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc > 1) max_eat = atoi(argv[1]);

    pthread_t threads[NUM_PHILOSOPHERS];

    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        sem_init(&chopsticks[i], 0, 1);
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
}*/

//CHAT GPT


/*
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define NUM_PHILOSOPHERS 5

sem_t chopsticks[NUM_PHILOSOPHERS];
sem_t room;  // countdown semaphore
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
    states[id] = 0;  // THINKING
    print_states();
    usleep(100000 + rand() % 100000);
}

void eat(int id) {
    states[id] = 2;  // EATING
    eat_counts[id]++;
    print_states();
    usleep(150000 + rand() % 100000);
    states[id] = 0;  // THINKING again
    print_states();
}

void* philosopher(void* arg) {
    int id = *(int*)arg;

    while (eat_counts[id] < max_eat) {
        think(id);

        pthread_mutex_lock(&state_lock);
        states[id] = 1;  // HUNGRY
        print_states();
        pthread_mutex_unlock(&state_lock);

        // Countdown semaphore: prevent deadlock
        sem_wait(&room);

        // Wait until neighbors are not eating and fewer than 2 are eating
        pthread_mutex_lock(&state_lock);
        while (states[left(id)] == 2 || states[right(id)] == 2 || eating_now >= 2) {
            pthread_mutex_unlock(&state_lock);
            usleep(50000);
            pthread_mutex_lock(&state_lock);
        }
        eating_now++;
        pthread_mutex_unlock(&state_lock);

        // Pick up chopsticks
        sem_wait(&chopsticks[id]);
        sem_wait(&chopsticks[right(id)]);

        eat(id);

        sem_post(&chopsticks[id]);
        sem_post(&chopsticks[right(id)]);

        pthread_mutex_lock(&state_lock);
        eating_now--;
        pthread_mutex_unlock(&state_lock);

        sem_post(&room);  // leave the room
    }

    states[id] = 3;  // DONE
    print_states();
    free(arg);
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc > 1) max_eat = atoi(argv[1]);

    pthread_t threads[NUM_PHILOSOPHERS];
    sem_init(&room, 0, NUM_PHILOSOPHERS - 1);  // Countdown semaphore

    for (int i = 0; i < NUM_PHILOSOPHERS; ++i) {
        sem_init(&chopsticks[i], 0, 1);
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
}*/




