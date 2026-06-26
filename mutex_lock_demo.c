#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_THREADS 10
#define ITERATIONS 10000

/* Global counter variable */
int counter = 0;

/* Global mutex lock */
pthread_mutex_t mutex_lock;

/* Structure to pass data to threads */
typedef struct {
    int thread_id;
    int use_mutex;  /* 1 = with mutex, 0 = without mutex */
} thread_args_t;

/**
 * Thread function that increments the counter
 * Demonstrates race condition without mutex and proper synchronization with mutex
 * 
 * @param arg: pointer to thread_args_t structure containing thread ID and mutex flag
 * @return NULL
 */
void* increment_counter(void* arg) {
    thread_args_t* args = (thread_args_t*)arg;
    int thread_id = args->thread_id;
    int use_mutex = args->use_mutex;
    
    /* Each thread increments the counter ITERATIONS times */
    for (int i = 0; i < ITERATIONS; i++) {
        if (use_mutex) {
            /* LOCK: Acquire the mutex before critical section */
            pthread_mutex_lock(&mutex_lock);
            
            /* CRITICAL SECTION: Only one thread can execute this at a time */
            counter++;
            
            /* UNLOCK: Release the mutex after critical section */
            pthread_mutex_unlock(&mutex_lock);
        } else {
            /* WITHOUT MUTEX: Race condition occurs here */
            counter++;
        }
    }
    
    printf("Thread %d completed\n", thread_id);
    free(args);
    pthread_exit(NULL);
}

/**
 * Function to run the demonstration WITHOUT mutex
 * This shows the race condition problem
 */
void test_without_mutex() {
    printf("\n========================================\n");
    printf("TEST 1: WITHOUT MUTEX (Race Condition)\n");
    printf("========================================\n");
    printf("Expected counter value: %d\n", NUM_THREADS * ITERATIONS);
    printf("(because %d threads × %d iterations)\n\n", NUM_THREADS, ITERATIONS);
    
    counter = 0;  /* Reset counter */
    pthread_t threads[NUM_THREADS];
    
    /* Create threads without mutex protection */
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_args_t* args = (thread_args_t*)malloc(sizeof(thread_args_t));
        args->thread_id = i;
        args->use_mutex = 0;  /* No mutex */
        
        if (pthread_create(&threads[i], NULL, increment_counter, (void*)args) != 0) {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all threads to complete */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("\n❌ ACTUAL counter value (WITHOUT MUTEX): %d\n", counter);
    printf("⚠️  RESULT: Inconsistent! Counter value is LESS than expected\n");
    printf("   This is because multiple threads read the same value,\n");
    printf("   increment it, and write back the same result.\n");
    printf("   Some increments are LOST due to race conditions.\n");
}

/**
 * Function to run the demonstration WITH mutex
 * This shows proper synchronization
 */
void test_with_mutex() {
    printf("\n========================================\n");
    printf("TEST 2: WITH MUTEX (Synchronized)\n");
    printf("========================================\n");
    printf("Expected counter value: %d\n", NUM_THREADS * ITERATIONS);
    printf("(because %d threads × %d iterations)\n\n", NUM_THREADS, ITERATIONS);
    
    counter = 0;  /* Reset counter */
    pthread_t threads[NUM_THREADS];
    
    /* Initialize the mutex */
    if (pthread_mutex_init(&mutex_lock, NULL) != 0) {
        perror("pthread_mutex_init failed");
        exit(EXIT_FAILURE);
    }
    
    /* Create threads with mutex protection */
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_args_t* args = (thread_args_t*)malloc(sizeof(thread_args_t));
        args->thread_id = i;
        args->use_mutex = 1;  /* With mutex */
        
        if (pthread_create(&threads[i], NULL, increment_counter, (void*)args) != 0) {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all threads to complete */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("\n✅ ACTUAL counter value (WITH MUTEX): %d\n", counter);
    printf("✓  RESULT: Correct! Counter value matches expected value\n");
    printf("   Mutex ensures only one thread accesses the counter at a time.\n");
    printf("   All increments are preserved and the final count is accurate.\n");
    
    /* Destroy the mutex */
    if (pthread_mutex_destroy(&mutex_lock) != 0) {
        perror("pthread_mutex_destroy failed");
        exit(EXIT_FAILURE);
    }
}

/**
 * Main function
 * Runs both tests to demonstrate the importance of mutex locks
 */
int main() {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║     Practical Session 1: Mutex Lock Demonstration      ║\n");
    printf("║         Objective: Demonstrate Race Conditions         ║\n");
    printf("║      and Mutual Exclusion using Mutex Locks            ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");
    
    printf("\nThis program demonstrates the critical importance of mutex locks\n");
    printf("in protecting shared resources from race conditions.\n");
    
    /* Test 1: Without mutex (shows race condition) */
    test_without_mutex();
    
    /* Test 2: With mutex (shows proper synchronization) */
    test_with_mutex();
    
    printf("\n════════════════════════════════════════════════════════\n");
    printf("KEY LEARNINGS:\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("1. Race Condition: Multiple threads access shared data simultaneously\n");
    printf("2. Mutual Exclusion: Mutex ensures only one thread accesses critical\n");
    printf("   section at a time\n");
    printf("3. Lock & Unlock: pthread_mutex_lock() and pthread_mutex_unlock()\n");
    printf("   define the critical section\n");
    printf("4. Data Integrity: Without synchronization, data corruption occurs\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    return EXIT_SUCCESS;
}
