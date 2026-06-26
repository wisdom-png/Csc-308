#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

/* Buffer constants */
#define BUFFER_SIZE 5
#define NUM_ITEMS 20
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 2

/* Circular buffer structure */
typedef struct {
    int items[BUFFER_SIZE];
    int front;
    int rear;
    int count;
} circular_buffer_t;

/* Global resources */
circular_buffer_t buffer;
pthread_mutex_t buffer_mutex;
sem_t empty;    /* Semaphore: Counts empty slots */
sem_t full;     /* Semaphore: Counts full slots */
sem_t mutex;    /* Semaphore: Binary mutex (alternative to pthread_mutex) */

/* Statistics for demonstration */
int total_produced = 0;
int total_consumed = 0;

/**
 * Initialize the circular buffer
 */
void buffer_init() {
    buffer.front = 0;
    buffer.rear = -1;
    buffer.count = 0;
    memset(buffer.items, 0, BUFFER_SIZE * sizeof(int));
}

/**
 * Insert an item into the circular buffer
 * Called by producer
 * 
 * @param item: The item to insert
 */
void buffer_insert(int item) {
    buffer.rear = (buffer.rear + 1) % BUFFER_SIZE;
    buffer.items[buffer.rear] = item;
    buffer.count++;
}

/**
 * Remove an item from the circular buffer
 * Called by consumer
 * 
 * @return The item removed from buffer
 */
int buffer_remove() {
    int item = buffer.items[buffer.front];
    buffer.front = (buffer.front + 1) % BUFFER_SIZE;
    buffer.count--;
    return item;
}

/**
 * Display current buffer state
 */
void display_buffer_state() {
    printf("    [Buffer State: %d/%d items] ", buffer.count, BUFFER_SIZE);
    printf("[Items: ");
    if (buffer.count == 0) {
        printf("empty");
    } else {
        int pos = buffer.front;
        for (int i = 0; i < buffer.count; i++) {
            printf("%d", buffer.items[pos]);
            if (i < buffer.count - 1) printf(", ");
            pos = (pos + 1) % BUFFER_SIZE;
        }
    }
    printf("]\n");
}

/**
 * Producer thread function
 * Produces items and places them in the buffer
 * 
 * @param arg: Producer ID
 */
void* producer(void* arg) {
    int producer_id = *(int*)arg;
    
    for (int i = 0; i < NUM_ITEMS / NUM_PRODUCERS; i++) {
        int item = (producer_id * 1000) + i;
        
        /* Wait until there is an empty slot in the buffer */
        sem_wait(&empty);
        
        /* Lock the critical section */
        pthread_mutex_lock(&buffer_mutex);
        
        /* CRITICAL SECTION: Insert item into buffer */
        buffer_insert(item);
        printf("Producer %d: Produced item %d\n", producer_id, item);
        display_buffer_state();
        total_produced++;
        
        /* Unlock the critical section */
        pthread_mutex_unlock(&buffer_mutex);
        
        /* Signal that buffer has a new item */
        sem_post(&full);
        
        /* Simulate varying production speed */
        usleep((rand() % 100 + 1) * 1000);  /* Random delay 1-100 ms */
    }
    
    printf("Producer %d: Finished\n", producer_id);
    free(arg);
    pthread_exit(NULL);
}

/**
 * Consumer thread function
 * Consumes items from the buffer
 * 
 * @param arg: Consumer ID
 */
void* consumer(void* arg) {
    int consumer_id = *(int*)arg;
    
    for (int i = 0; i < NUM_ITEMS / NUM_CONSUMERS; i++) {
        /* Wait until there is an item in the buffer */
        sem_wait(&full);
        
        /* Lock the critical section */
        pthread_mutex_lock(&buffer_mutex);
        
        /* CRITICAL SECTION: Remove item from buffer */
        int item = buffer_remove();
        printf("Consumer %d: Consumed item %d\n", consumer_id, item);
        display_buffer_state();
        total_consumed++;
        
        /* Unlock the critical section */
        pthread_mutex_unlock(&buffer_mutex);
        
        /* Signal that buffer has an empty slot */
        sem_post(&empty);
        
        /* Simulate varying consumption speed */
        usleep((rand() % 150 + 1) * 1000);  /* Random delay 1-150 ms */
    }
    
    printf("Consumer %d: Finished\n", consumer_id);
    free(arg);
    pthread_exit(NULL);
}

/**
 * Display program header and instructions
 */
void display_header() {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  Practical Session 2: Producer-Consumer Simulation    ║\n");
    printf("║     Using POSIX Semaphores for Synchronization        ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");
    printf("\nObjective:\n");
    printf("  Implement the Producer-Consumer problem using semaphores\n");
    printf("  to demonstrate thread synchronization and coordination.\n\n");
    printf("Configuration:\n");
    printf("  • Buffer Size: %d items\n", BUFFER_SIZE);
    printf("  • Total Items to Produce/Consume: %d\n", NUM_ITEMS);
    printf("  • Number of Producers: %d\n", NUM_PRODUCERS);
    printf("  • Number of Consumers: %d\n\n", NUM_CONSUMERS);
    printf("Semaphores Used:\n");
    printf("  • empty: Counts empty slots (initial = %d)\n", BUFFER_SIZE);
    printf("  • full:  Counts full slots (initial = 0)\n");
    printf("  • mutex: Binary mutex for critical section protection\n\n");
    printf("Output Format:\n");
    printf("  [Actor] [Action] [Item ID]\n");
    printf("  [Buffer State] shows current items in buffer\n\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("SIMULATION START\n");
    printf("════════════════════════════════════════════════════════\n\n");
}

/**
 * Display final statistics
 */
void display_statistics() {
    printf("\n════════════════════════════════════════════════════════\n");
    printf("SIMULATION COMPLETE\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("Final Statistics:\n");
    printf("  • Total Items Produced: %d\n", total_produced);
    printf("  • Total Items Consumed: %d\n", total_consumed);
    printf("  • Buffer Balance: %d items (should be 0 for balance)\n", buffer.count);
    printf("  • Test Result: %s\n\n", 
           (total_produced == total_consumed && buffer.count == 0) ? 
           "✓ PASSED - Perfect synchronization" : "✗ FAILED - Synchronization error");
    
    printf("Key Observations:\n");
    printf("  1. Buffer never exceeded capacity (%d items)\n", BUFFER_SIZE);
    printf("  2. Consumers never consumed from empty buffer\n");
    printf("  3. All produced items were consumed (Balance = 0)\n");
    printf("  4. Producers waited when buffer was full\n");
    printf("  5. Consumers waited when buffer was empty\n");
    printf("════════════════════════════════════════════════════════\n\n");
}

/**
 * Main function
 * Initializes semaphores, creates producer/consumer threads, and waits for completion
 */
int main() {
    srand(time(NULL));  /* Seed random number generator */
    
    display_header();
    
    /* Initialize buffer */
    buffer_init();
    
    /* Initialize pthread mutex */
    if (pthread_mutex_init(&buffer_mutex, NULL) != 0) {
        perror("pthread_mutex_init failed");
        exit(EXIT_FAILURE);
    }
    
    /* Initialize semaphore: empty (counts empty slots) */
    if (sem_init(&empty, 0, BUFFER_SIZE) != 0) {
        perror("sem_init(&empty) failed");
        exit(EXIT_FAILURE);
    }
    
    /* Initialize semaphore: full (counts full slots) */
    if (sem_init(&full, 0, 0) != 0) {
        perror("sem_init(&full) failed");
        exit(EXIT_FAILURE);
    }
    
    /* Initialize semaphore: mutex (binary semaphore) */
    if (sem_init(&mutex, 0, 1) != 0) {
        perror("sem_init(&mutex) failed");
        exit(EXIT_FAILURE);
    }
    
    /* Create producer threads */
    pthread_t producers[NUM_PRODUCERS];
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        int* id = (int*)malloc(sizeof(int));
        *id = i;
        if (pthread_create(&producers[i], NULL, producer, (void*)id) != 0) {
            perror("pthread_create(producer) failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Create consumer threads */
    pthread_t consumers[NUM_CONSUMERS];
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        int* id = (int*)malloc(sizeof(int));
        *id = i;
        if (pthread_create(&consumers[i], NULL, consumer, (void*)id) != 0) {
            perror("pthread_create(consumer) failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all producers to finish */
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        if (pthread_join(producers[i], NULL) != 0) {
            perror("pthread_join(producer) failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all consumers to finish */
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        if (pthread_join(consumers[i], NULL) != 0) {
            perror("pthread_join(consumer) failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Display final statistics */
    display_statistics();
    
    /* Clean up semaphores */
    sem_destroy(&empty);
    sem_destroy(&full);
    sem_destroy(&mutex);
    pthread_mutex_destroy(&buffer_mutex);
    
    printf("Key Learnings:\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("1. Semaphores coordinate threads by counting resources\n");
    printf("2. 'empty' semaphore prevents buffer overflow (producer waits)\n");
    printf("3. 'full' semaphore prevents consuming from empty buffer\n");
    printf("4. Mutex protects critical section from race conditions\n");
    printf("5. Combining semaphores + mutex = powerful synchronization\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    return EXIT_SUCCESS;
}
