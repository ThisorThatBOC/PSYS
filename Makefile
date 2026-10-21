USER_NAME := $(shell whoami)
TIMESTAMP := $(shell date +%Y%m%d_%H%M%S)
FILENAME := $(USER_NAME).$(TIMESTAMP).txt
BUILD_DIR := Build

all: $(BUILD_DIR)/$(FILENAME)

$(BUILD_DIR)/$(FILENAME): $(BUILD_DIR)/data.txt
	cp $(BUILD_DIR)/data.txt $(BUILD_DIR)/$(FILENAME)

$(BUILD_DIR)/data.txt: | $(BUILD_DIR)
	echo $(TIMESTAMP) > $(BUILD_DIR)/data.txt

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)
