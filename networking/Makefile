# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -O2

# Libraries
LIBS = -lrt

# Source files
CLIENT_SRC = client.c sham.c sender.c
SERVER_SRC = server.c sham.c receiver.c

# Executables
CLIENT_BIN = client
SERVER_BIN = server
# Default target: build all
all: $(CLIENT_BIN) $(SERVER_BIN) 
# Build client
$(CLIENT_BIN): $(CLIENT_SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Build server
$(SERVER_BIN): $(SERVER_SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)


# Clean build files and logs
clean:
	rm -f $(CLIENT_BIN) $(SERVER_BIN) $(SENDER_BIN) $(RECEIVER_BIN) *.o *.txt

# Run client with logging
# Example: make run-client LOG=1 ARGS="127.0.0.1 8080 --chat"
run-client:
	@echo "Running client..."
	@RUDP_LOG=$(LOG) ./$(CLIENT_BIN) $(ARGS)

# Run server with logging
# Example: make run-server LOG=1 ARGS="8080 --chat"
run-server:
	@echo "Running server..."
	@RUDP_LOG=$(LOG) ./$(SERVER_BIN) $(ARGS)

# Run sender with logging
# Example: make run-sender LOG=1 ARGS="127.0.0.1 8080 input.txt"
run-sender:
	@echo "Running sender..."
	@RUDP_LOG=$(LOG) ./$(SENDER_BIN) $(ARGS)

# Run receiver with logging
# Example: make run-receiver LOG=1 ARGS="8080 output.txt"
run-receiver:
	@echo "Running receiver..."
	@RUDP_LOG=$(LOG) ./$(RECEIVER_BIN) $(ARGS)
