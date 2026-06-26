#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h>

/* Shared memory constants */
#define SHM_KEY 12345           /* Unique identifier for shared memory */
#define SHM_SIZE 1024           /* Size of shared memory segment in bytes */
#define MAX_MESSAGES 10         /* Maximum messages in the buffer */

/* Semaphore names */
#define SEM_EMPTY_NAME "/sem_empty"
#define SEM_FULL_NAME  "/sem_full"
#define SEM_MUTEX_NAME "/sem_mutex"

/* Data structure for shared message buffer */
typedef struct {
    char message[256];
    int sender_pid;
    int message_id;
} shared_message_t;

/* Main shared memory structure */
typedef struct {
    shared_message_t messages[MAX_MESSAGES];
    int message_count;
    int next_write_index;
    int next_read_index;
} shared_buffer_t;

/**
 * Create a named semaphore
 */
sem_t* create_semaphore(const char *name, unsigned int initial_value) {
    /* Remove existing semaphore if it exists */
    sem_unlink(name);
    
    /* Create new semaphore */
    sem_t *sem = sem_open(name, O_CREAT | O_EXCL, 0644, initial_value);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        exit(EXIT_FAILURE);
    }
    
    return sem;
}

/**
 * Open an existing named semaphore
 */
sem_t* open_semaphore(const char *name) {
    sem_t *sem = sem_open(name, 0);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        exit(EXIT_FAILURE);
    }
    
    return sem;
}

/**
 * Close and unlink a named semaphore
 */
void destroy_semaphore(sem_t *sem, const char *name) {
    if (sem != NULL) {
        sem_close(sem);
        sem_unlink(name);
    }
}

/**
 * Display program header
 */
void display_header() {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║     Practical Session 4: Shared Memory IPC             ║\n");
    printf("║        Inter-Process Communication Demo               ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    printf("Objective:\n");
    printf("  Demonstrate inter-process communication using shared\n");
    printf("  memory segments with semaphore synchronization.\n\n");
    printf("Shared Memory Details:\n");
    printf("  • Key: %d\n", SHM_KEY);
    printf("  • Size: %d bytes\n", SHM_SIZE);
    printf("  • Capacity: %d messages\n", MAX_MESSAGES);
    printf("  • Message size: %lu bytes each\n\n", sizeof(shared_message_t));
    printf("Synchronization:\n");
    printf("  • Named semaphores for POSIX compatibility\n");
    printf("  • Mutex protection for critical section\n");
    printf("  • Empty/Full counters for buffer management\n\n");
}

/**
 * Display menu options
 */
void display_menu() {
    printf("\n════════════════════════════════════════════════════════\n");
    printf("SHARED MEMORY IPC DEMO - SELECT OPERATION\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("1. Initialize Shared Memory & Semaphores\n");
    printf("2. Send Message (Producer)\n");
    printf("3. Receive Message (Consumer)\n");
    printf("4. View Shared Memory Buffer\n");
    printf("5. Cleanup Resources\n");
    printf("6. Exit\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("Select option (1-6): ");
}

/**
 * Initialize shared memory segment
 */
int initialize_shared_memory() {
    printf("\n[INITIALIZING SHARED MEMORY]\n");
    printf("────────────────────────────────────────────────────────\n");
    
    /* Create shared memory segment */
    int shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget failed");
        return -1;
    }
    
    printf("✓ Shared memory segment created\n");
    printf("  • ID: %d\n", shmid);
    printf("  • Key: %d\n", SHM_KEY);
    printf("  • Size: %d bytes\n", SHM_SIZE);
    
    /* Attach shared memory */
    shared_buffer_t *buffer = (shared_buffer_t *)shmat(shmid, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat failed");
        return -1;
    }
    
    printf("✓ Shared memory attached\n");
    printf("  • Address: %p\n", (void *)buffer);
    
    /* Initialize buffer */
    buffer->message_count = 0;
    buffer->next_write_index = 0;
    buffer->next_read_index = 0;
    memset(buffer->messages, 0, MAX_MESSAGES * sizeof(shared_message_t));
    
    printf("✓ Buffer initialized and cleared\n");
    
    /* Detach from shared memory */
    if (shmdt(buffer) == -1) {
        perror("shmdt failed");
        return -1;
    }
    
    printf("✓ Shared memory detached\n");
    printf("────────────────────────────────────────────────────────\n");
    
    return shmid;
}

/**
 * Send a message to shared memory
 */
void send_message() {
    printf("\n[SENDING MESSAGE]\n");
    printf("────────────────────────────────────────────────────────\n");
    
    char message[256];
    printf("Enter message (max 255 chars): ");
    fgets(message, sizeof(message), stdin);
    
    /* Remove newline if present */
    size_t len = strlen(message);
    if (message[len-1] == '\n') {
        message[len-1] = '\0';
    }
    
    /* Get shared memory */
    int shmid = shmget(SHM_KEY, SHM_SIZE, 0);
    if (shmid == -1) {
        printf("✗ Shared memory not found. Initialize first!\n");
        return;
    }
    
    /* Attach to shared memory */
    shared_buffer_t *buffer = (shared_buffer_t *)shmat(shmid, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat failed");
        return;
    }
    
    /* Open semaphores */
    sem_t *sem_empty = open_semaphore(SEM_EMPTY_NAME);
    sem_t *sem_full = open_semaphore(SEM_FULL_NAME);
    sem_t *sem_mutex = open_semaphore(SEM_MUTEX_NAME);
    
    printf("✓ Connected to shared memory\n");
    printf("✓ Semaphores opened\n");
    
    /* Check if buffer has space */
    printf("→ Waiting for empty slot in buffer...\n");
    sem_wait(sem_empty);
    
    /* Lock critical section */
    sem_wait(sem_mutex);
    
    /* Add message to buffer */
    int write_idx = buffer->next_write_index;
    strcpy(buffer->messages[write_idx].message, message);
    buffer->messages[write_idx].sender_pid = getpid();
    buffer->messages[write_idx].message_id = buffer->message_count;
    
    /* Update buffer state */
    buffer->message_count++;
    buffer->next_write_index = (buffer->next_write_index + 1) % MAX_MESSAGES;
    
    printf("✓ Message added to buffer\n");
    printf("  • Message: \"%s\"\n", message);
    printf("  • Sender PID: %d\n", getpid());
    printf("  • Buffer position: %d\n", write_idx);
    printf("  • Messages in buffer: %d/%d\n", buffer->message_count, MAX_MESSAGES);
    
    /* Unlock critical section */
    sem_post(sem_mutex);
    
    /* Signal that buffer has data */
    sem_post(sem_full);
    
    printf("✓ Message sent successfully\n");
    
    /* Cleanup */
    shmdt(buffer);
    sem_close(sem_empty);
    sem_close(sem_full);
    sem_close(sem_mutex);
    
    printf("────────────────────────────────────────────────────────\n");
}

/**
 * Receive a message from shared memory
 */
void receive_message() {
    printf("\n[RECEIVING MESSAGE]\n");
    printf("────────────────────────────────────────────────────────\n");
    
    /* Get shared memory */
    int shmid = shmget(SHM_KEY, SHM_SIZE, 0);
    if (shmid == -1) {
        printf("✗ Shared memory not found. Initialize first!\n");
        return;
    }
    
    /* Attach to shared memory */
    shared_buffer_t *buffer = (shared_buffer_t *)shmat(shmid, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat failed");
        return;
    }
    
    /* Open semaphores */
    sem_t *sem_empty = open_semaphore(SEM_EMPTY_NAME);
    sem_t *sem_full = open_semaphore(SEM_FULL_NAME);
    sem_t *sem_mutex = open_semaphore(SEM_MUTEX_NAME);
    
    printf("✓ Connected to shared memory\n");
    printf("✓ Semaphores opened\n");
    
    /* Check if buffer has messages */
    printf("→ Waiting for message in buffer...\n");
    sem_wait(sem_full);
    
    /* Lock critical section */
    sem_wait(sem_mutex);
    
    /* Read message from buffer */
    int read_idx = buffer->next_read_index;
    shared_message_t msg = buffer->messages[read_idx];
    
    /* Update buffer state */
    buffer->message_count--;
    buffer->next_read_index = (buffer->next_read_index + 1) % MAX_MESSAGES;
    
    printf("✓ Message retrieved from buffer\n");
    printf("  • Message: \"%s\"\n", msg.message);
    printf("  • Sender PID: %d\n", msg.sender_pid);
    printf("  • Message ID: %d\n", msg.message_id);
    printf("  • Receiver PID: %d\n", getpid());
    printf("  • Messages remaining: %d/%d\n", buffer->message_count, MAX_MESSAGES);
    
    /* Unlock critical section */
    sem_post(sem_mutex);
    
    /* Signal that buffer has empty slot */
    sem_post(sem_empty);
    
    printf("✓ Message received successfully\n");
    
    /* Cleanup */
    shmdt(buffer);
    sem_close(sem_empty);
    sem_close(sem_full);
    sem_close(sem_mutex);
    
    printf("────────────────────────────────────────────────────────\n");
}

/**
 * View shared memory buffer contents
 */
void view_buffer() {
    printf("\n[SHARED MEMORY BUFFER CONTENTS]\n");
    printf("────────────────────────────────────────────────────────\n");
    
    /* Get shared memory */
    int shmid = shmget(SHM_KEY, SHM_SIZE, 0);
    if (shmid == -1) {
        printf("✗ Shared memory not found. Initialize first!\n");
        return;
    }
    
    /* Attach to shared memory */
    shared_buffer_t *buffer = (shared_buffer_t *)shmat(shmid, NULL, 0);
    if (buffer == (void *)-1) {
        perror("shmat failed");
        return;
    }
    
    printf("Buffer Status:\n");
    printf("  • Total messages: %d/%d\n", buffer->message_count, MAX_MESSAGES);
    printf("  • Next write index: %d\n", buffer->next_write_index);
    printf("  • Next read index: %d\n", buffer->next_read_index);
    printf("────────────────────────────────────────────────────────\n");
    
    if (buffer->message_count == 0) {
        printf("Buffer is EMPTY\n");
    } else {
        printf("Messages in buffer:\n");
        printf("┌─────┬──────────────────────────────┬────────┐\n");
        printf("│ Idx │ Message                      │ PID    │\n");
        printf("├─────┼──────────────────────────────┼────────┤\n");
        
        for (int i = 0; i < MAX_MESSAGES; i++) {
            if (buffer->messages[i].message[0] != '\0') {
                printf("│ %3d │ %-28s │ %6d │\n", 
                       i, 
                       buffer->messages[i].message, 
                       buffer->messages[i].sender_pid);
            }
        }
        
        printf("└─────┴──────────────────────────────┴────────┘\n");
    }
    
    printf("────────────────────────────────────────────────────────\n");
    
    /* Cleanup */
    shmdt(buffer);
}

/**
 * Cleanup shared memory and semaphores
 */
void cleanup_resources() {
    printf("\n[CLEANING UP RESOURCES]\n");
    printf("────────────────────────────────────────────────────────\n");
    
    /* Remove shared memory */
    int shmid = shmget(SHM_KEY, SHM_SIZE, 0);
    if (shmid != -1) {
        if (shmctl(shmid, IPC_RMID, NULL) == 0) {
            printf("✓ Shared memory segment removed\n");
        } else {
            perror("shmctl failed");
        }
    } else {
        printf("✗ Shared memory not found\n");
    }
    
    /* Remove semaphores */
    sem_unlink(SEM_EMPTY_NAME);
    printf("✓ Semaphore '%s' removed\n", SEM_EMPTY_NAME);
    
    sem_unlink(SEM_FULL_NAME);
    printf("✓ Semaphore '%s' removed\n", SEM_FULL_NAME);
    
    sem_unlink(SEM_MUTEX_NAME);
    printf("✓ Semaphore '%s' removed\n", SEM_MUTEX_NAME);
    
    printf("────────────────────────────────────────────────────────\n");
    printf("✓ All resources cleaned up\n");
}

/**
 * Main function
 */
int main() {
    display_header();
    
    int choice;
    int shmid = -1;
    
    while (1) {
        display_menu();
        scanf("%d", &choice);
        getchar();  /* Consume newline */
        
        switch (choice) {
            case 1:
                /* Initialize with semaphore creation */
                shmid = initialize_shared_memory();
                if (shmid != -1) {
                    /* Create named semaphores */
                    printf("\n[CREATING NAMED SEMAPHORES]\n");
                    printf("────────────────────────────────────────────────────────\n");
                    
                    create_semaphore(SEM_EMPTY_NAME, MAX_MESSAGES);
                    printf("✓ Created semaphore: %s (initial = %d)\n", 
                           SEM_EMPTY_NAME, MAX_MESSAGES);
                    
                    create_semaphore(SEM_FULL_NAME, 0);
                    printf("✓ Created semaphore: %s (initial = 0)\n", 
                           SEM_FULL_NAME);
                    
                    create_semaphore(SEM_MUTEX_NAME, 1);
                    printf("✓ Created semaphore: %s (initial = 1)\n", 
                           SEM_MUTEX_NAME);
                    
                    printf("────────────────────────────────────────────────────────\n");
                    printf("System ready for IPC!\n");
                }
                break;
            
            case 2:
                send_message();
                break;
            
            case 3:
                receive_message();
                break;
            
            case 4:
                view_buffer();
                break;
            
            case 5:
                cleanup_resources();
                break;
            
            case 6:
                printf("\nExiting...\n");
                cleanup_resources();
                return EXIT_SUCCESS;
            
            default:
                printf("Invalid choice! Please select 1-6.\n");
        }
    }
    
    return EXIT_SUCCESS;
}
