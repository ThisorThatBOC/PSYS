CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = 

SRC_DIR = src
BUILD_DIR = build
TARGET_NAME = program
BINARY = $(BUILD_DIR)/$(TARGET_NAME)

SRC = $(SRC_DIR)/Main.c
OBJ = $(BUILD_DIR)/Main.o

all: $(BINARY)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BINARY): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

run: $(BINARY)
	./$(BINARY)

clean:
	rm -rf $(BUILD_DIR)
