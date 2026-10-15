USER_NAME := $(shell whoami)
TIMESTAMP := $(shell date +%Y%m%d_%H%M%S)
FILENAME := $(USER_NAME).$(TIMESTAMP).txt
BUILD_DIR := Build

all:
	mkdir -p $(BUILD_DIR)
	echo $(TIMESTAMP) > $(BUILD_DIR)/data.txt
	cp $(BUILD_DIR)/data.txt $(BUILD_DIR)/$(FILENAME)

clean:
	rm -rf $(BUILD_DIR)
