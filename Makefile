CC = gcc
CFLAGS = -Wall -Wextra -g -std=c99
LDFLAGS = -lpthread -lrt
TARGET = shared_memory_demo
SOURCES = shared_memory_ipc.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Compilation successful!"
	@echo "Run with: ./$(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
	@echo "✓ Clean successful!"

cleanup-ipc:
	@echo "Cleaning IPC resources..."
	@ipcrm -a 2>/dev/null || true
	@rm -f /dev/shm/sem_* 2>/dev/null || true
	@echo "✓ IPC resources cleaned"

help:
	@echo "Available targets:"
	@echo "  make           - Compile the program"
	@echo "  make clean     - Remove compiled files"
	@echo "  make cleanup-ipc - Clean IPC resources"
	@echo "  make help      - Show this help message"
