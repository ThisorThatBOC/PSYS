CC = gcc
CFLAGS = -ansi -Wall -Wextra -D_DEFAULT_SOURCE
LDFLAGS = 

SRC_DIR = src
BUILD_DIR = build
TARGET_NAME = program
BINARY = $(BUILD_DIR)/$(TARGET_NAME)
SRC = $(wildcard $(SRC_DIR)/*.c)

OBJ = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRC))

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
