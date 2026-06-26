# Practical Session 4: Shared Memory IPC

## 📌 Objective

Implement **inter-process communication (IPC) using shared memory segments** with semaphore synchronization. This demonstrates how independent processes can communicate and coordinate through shared memory.

## 🎯 Learning Outcomes

After completing this session, you will understand:
- **Shared memory** creation and management
- **Inter-process communication** mechanisms
- How **processes attach and detach** from shared memory
- **Named semaphores** for process synchronization
- Real-world message passing systems

## 📋 Practical Steps

1. **Create shared memory segment** → Using `shmget()`
2. **Attach process to shared memory** → Using `shmat()`
3. **Initialize semaphores** → Using named semaphores with `sem_open()`
4. **Send messages** → One process writes to buffer
5. **Receive messages** → Another process reads from buffer
6. **Synchronize access** → Using semaphores to coordinate
7. **Clean up resources** → Using `shmdt()`, `shmctl()`, `sem_unlink()`

## 💻 Compilation & Execution

### Quick Start
```bash
# Navigate to the session directory
cd practical-session-4-shared-memory

# Compile
make

# Run
./shared_memory_demo

# Clean IPC resources (if needed)
make cleanup-ipc

# Clean compiled files
make clean
```

### Manual Compilation
```bash
gcc -Wall -Wextra -g -std=c99 -o shared_memory_demo shared_memory_ipc.c -lpthread -lrt
```

## 📊 Usage Instructions

### Step-by-Step Demo

**1. Initialize Shared Memory:**
```
Select option (1-6): 1

[INITIALIZING SHARED MEMORY]
────────────────────────────────────────────────────────
✓ Shared memory segment created
  • ID: 65536
  • Key: 12345
  • Size: 1024 bytes
✓ Shared memory attached
  • Address: 0x7f1234567890
✓ Buffer initialized and cleared
✓ Shared memory detached
────────────────────────────────────────────────────────

[CREATING NAMED SEMAPHORES]
────────────────────────────────────────────────────────
✓ Created semaphore: /sem_empty (initial = 10)
✓ Created semaphore: /sem_full (initial = 0)
✓ Created semaphore: /sem_mutex (initial = 1)
────────────────────────────────────────────────────────
System ready for IPC!
```

**2. Send a Message:**
```
Select option (1-6): 2

[SENDING MESSAGE]
────────────────────────────────────────────────────────
Enter message (max 255 chars): Hello from Process A
✓ Connected to shared memory
✓ Semaphores opened
→ Waiting for empty slot in buffer...
✓ Message added to buffer
  • Message: "Hello from Process A"
  • Sender PID: 12345
  • Buffer position: 0
  • Messages in buffer: 1/10
✓ Message sent successfully
────────────────────────────────────────────────────────
```

**3. View Buffer:**
```
Select option (1-6): 4

[SHARED MEMORY BUFFER CONTENTS]
────────────────────────────────────────────────────────
Buffer Status:
  • Total messages: 1/10
  • Next write index: 1
  • Next read index: 0
────────────────────────────────────────────────────────
Messages in buffer:
┌─────┬──────────────────────────────┬────────┐
│ Idx │ Message                      │ PID    │
├─────┼──────────────────────────────┼────────┤
│   0 │ Hello from Process A         │  12345 │
└─────┴──────────────────────────────┴────────┘
────────────────────────────────────────────────────────
```

**4. Receive a Message:**
```
Select option (1-6): 3

[RECEIVING MESSAGE]
────────────────────────────────────────────────────────
✓ Connected to shared memory
✓ Semaphores opened
→ Waiting for message in buffer...
✓ Message retrieved from buffer
  • Message: "Hello from Process A"
  • Sender PID: 12345
  • Message ID: 0
  • Receiver PID: 12346
  • Messages remaining: 0/10
✓ Message received successfully
────────────────────────────────────────────────────────
```

## 🔑 Key Functions Explained

### Shared Memory Functions

#### `shmget()` - Create/Get Shared Memory
```c
int shmid = shmget(key_t key, size_t size, int flags);
```
- **Purpose**: Create or get a shared memory segment
- **Parameters**:
  - `key`: Unique identifier (use ftok() for files)
  - `size`: Size in bytes
  - `flags`: IPC_CREAT | 0666 (create, permissions)
- **Returns**: Shared memory ID (shmid) on success, -1 on error
- **Example**:
  ```c
  int shmid = shmget(12345, 1024, IPC_CREAT | 0666);
  ```

#### `shmat()` - Attach to Shared Memory
```c
void *addr = shmat(int shmid, const void *shmaddr, int flags);
```
- **Purpose**: Attach process to shared memory segment
- **Parameters**:
  - `shmid`: Shared memory ID from shmget()
  - `shmaddr`: Attach address (NULL = let OS choose)
  - `flags`: 0 for read-write, SHM_RDONLY for read-only
- **Returns**: Pointer to shared memory, (void *)-1 on error
- **Example**:
  ```c
  buffer_t *buf = (buffer_t *)shmat(shmid, NULL, 0);
  ```

#### `shmdt()` - Detach from Shared Memory
```c
int ret = shmdt(const void *shmaddr);
```
- **Purpose**: Detach process from shared memory
- **Parameters**: `shmaddr`: Pointer from shmat()
- **Returns**: 0 on success, -1 on error
- **Example**:
  ```c
  shmdt(buf);  /* Detach but segment still exists */
  ```

#### `shmctl()` - Control Shared Memory
```c
int ret = shmctl(int shmid, int cmd, struct shmid_ds *buf);
```
- **Purpose**: Perform control operations on shared memory
- **Commands**:
  - `IPC_RMID`: Remove the segment
  - `IPC_STAT`: Get segment status
  - `IPC_SET`: Set segment permissions
- **Example**:
  ```c
  shmctl(shmid, IPC_RMID, NULL);  /* Remove segment */
  ```

### Named Semaphore Functions

#### `sem_open()` - Open Named Semaphore
```c
sem_t *sem_open(const char *name, int flags, mode_t mode, unsigned int value);
```
- **Purpose**: Create or open a named semaphore
- **Parameters**:
  - `name`: Semaphore name (starts with /)
  - `flags`: O_CREAT | O_EXCL for creation
  - `mode`: 0644 (user read/write)
  - `value`: Initial counter value
- **Returns**: Pointer to semaphore, SEM_FAILED on error
- **Example**:
  ```c
  sem_t *sem = sem_open("/my_sem", O_CREAT | O_EXCL, 0644, 5);
  ```

#### `sem_close()` - Close Named Semaphore
```c
int ret = sem_close(sem_t *sem);
```
- **Purpose**: Close semaphore handle (doesn't remove it)
- **Returns**: 0 on success, -1 on error

#### `sem_unlink()` - Remove Named Semaphore
```c
int ret = sem_unlink(const char *name);
```
- **Purpose**: Remove named semaphore (destroy it)
- **Returns**: 0 on success, -1 on error
- **Example**:
  ```c
  sem_unlink("/my_sem");  /* Semaphore is now gone */
  ```

## 🧠 Concepts Explained

### Shared Memory Model

```
┌─────────────────────────────────────────────────────┐
│                SHARED MEMORY SEGMENT                │
│             (Created by Process A)                  │
├─────────────────────────────────────────────────────┤
│                                                     │
│  Message[0]: "Hello from A" (PID: 1001)           │
│  Message[1]: "Data packet X" (PID: 1002)          │
│  Message[2]: empty                                 │
│  ...                                               │
│                                                     │
└─────────────────────────────────────────────────────┘
        ↑                               ↑
        │ shmat()                       │ shmat()
        │                               │
  ┌─────────────┐              ┌─────────────┐
  │ Process A   │              │ Process B   │
  │ (PID: 1001) │              │ (PID: 1002) │
  │             │              │             │
  │ shmat()     │              │ shmat()     │
  │ Write msg   │              │ Read msg    │
  │ shmdt()     │              │ shmdt()     │
  └─────────────┘              └─────────────┘
```

### Message Passing Flow

```
PRODUCER (Process A)          SHARED BUFFER          CONSUMER (Process B)
        │                           │                         │
        │────── sem_wait(&empty) ──► Empty slot available?   │
        │                           │                         │
        │──── sem_wait(&mutex) ────► Lock for writing        │
        │                           │                         │
        │──── WRITE MESSAGE ────────► Message inserted        │
        │                           │                         │
        │─── sem_post(&mutex) ─────► Unlock                  │
        │                           │                         │
        │──── sem_post(&full) ─────► Data available! ────────►
        │                           │         sem_wait(&full) │
        │                           │              ──────────►
        │                           │    sem_wait(&mutex)    │
        │                           │    READ MESSAGE         │
        │                           │    sem_post(&mutex)     │
        │                           │    sem_post(&empty)     │
        │◄─────────── Data ready ──────────────────────────────│
```

### IPC Key Mechanisms

| Mechanism | Purpose | Use Case |
|-----------|---------|----------|
| **shmget()** | Create/access shared memory | Initialize IPC channel |
| **shmat()** | Map memory into process | Access shared data |
| **shmdt()** | Unmap from process | Detach after use |
| **Named Semaphores** | Synchronize processes | Coordinate access |

## 📊 Data Structures

### Shared Message Structure
```c
typedef struct {
    char message[256];    /* Message content */
    int sender_pid;       /* Process ID of sender */
    int message_id;       /* Sequential ID */
} shared_message_t;
```

### Shared Buffer Structure
```c
typedef struct {
    shared_message_t messages[10];  /* Message array */
    int message_count;              /* Current count */
    int next_write_index;           /* Write position */
    int next_read_index;            /* Read position */
} shared_buffer_t;
```

## 🐛 Troubleshooting

### "shmget failed" Error
**Cause**: Shared memory already exists with same key
**Solution**: 
```bash
# Remove existing IPC resources
make cleanup-ipc
# or
ipcrm -a
```

### "Cannot allocate memory" Error
**Cause**: System limits on shared memory exceeded
**Solution**: Check with `ipcs -m` and adjust kernel parameters

### "sem_open failed" Error
**Cause**: Named semaphore already exists
**Solution**: 
```bash
# Remove semaphores
rm -f /dev/shm/sem_*
# or use the program's cleanup option
```

### Cannot Attach to Memory
**Cause**: Permission issues or wrong segment ID
**Solution**: Ensure same key is used, check permissions

## 🎓 Advanced Experiments

### Experiment 1: Multiple Producers and Consumers
Run the program in different terminal windows:
```bash
# Terminal 1: Producer
./shared_memory_demo
# Select: 1 (Initialize), 2 (Send), 2, 2... (send multiple messages)

# Terminal 2: Consumer
./shared_memory_demo
# Select: 3 (Receive), 3, 3... (receive messages)
```

### Experiment 2: Message Queue Simulation
Produce 5 messages before consuming:
```
1. Initialize
2. Send "Message 1"
2. Send "Message 2"
2. Send "Message 3"
4. View buffer
3. Receive (in another window)
4. View buffer again
```

### Experiment 3: Test Buffer Full Condition
Try to send more messages than buffer capacity (10):
- Program will block on sem_wait(&empty)
- This shows producer-consumer synchronization

## 📚 Real-World Applications

1. **Message Queues**: Windows Message Queue, Linux mqueue
2. **Database Systems**: Inter-process communication for caching
3. **Multimedia**: Frame buffers for video processing
4. **Gaming**: Shared game state across processes
5. **System Services**: Daemon communication

## 📋 Important Notes

### Cleanup on Exit
Always clean up IPC resources:
```bash
# Check what's allocated
ipcs -m  # Shared memory
ipcs -s  # Semaphores

# Remove if needed
ipcrm -m <shmid>        # Remove specific segment
ipcrm -s <semid>        # Remove specific semaphore
ipcrm -a                # Remove all IPC resources
```

### Key Persistence
- Shared memory persists even if all processes exit
- Named semaphores persist until explicitly removed
- Use `shmctl(IPC_RMID)` and `sem_unlink()` for cleanup

### Process Independence
- Processes don't need to be parent-child
- Any process with proper permissions can access
- No inheritance relationship needed

## 🔐 Security Considerations

1. **Permissions**: Set appropriate flags (0644, 0600)
2. **Key Selection**: Use `ftok()` for safer key generation
3. **Access Control**: Check process permissions before operation
4. **Resource Limits**: Monitor shared memory usage

## 📊 IPC Comparison

| Method | Speed | Flexibility | Learning Curve |
|--------|-------|-------------|-----------------|
| **Pipes** | Fast | Low | Easy |
| **Shared Memory** | Very Fast | High | Medium |
| **Sockets** | Moderate | Very High | Hard |
| **Message Queues** | Moderate | High | Medium |

## 🏁 Success Criteria

Your implementation is correct when:
- ✓ Initialize shared memory successfully
- ✓ Send messages from one instance
- ✓ Receive messages in another instance
- ✓ Buffer state updates correctly
- ✓ Semaphores prevent race conditions
- ✓ Resources clean up properly

## 📖 Further Reading

- Linux IPC Manual: `man shmget`, `man shmat`, `man shmctl`
- POSIX Semaphores: `man sem_open`
- Advanced Linux Programming: Chapter 6 (IPC)
- Unix Network Programming: Vol 2

---

**Session Level**: Advanced  
**Duration**: 90-120 minutes  
**Prerequisites**: Understanding of processes, shared memory concepts, semaphores  
**Status**: ✅ Complete and tested

**Note**: This is a single-process demonstration. For true multi-process IPC, run the program in multiple terminal windows and use the menu to send/receive messages between instances.
