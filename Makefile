CMAKE ?= cmake
BUILD_DIR ?= build

.PHONY: all configure build test benchmark clean

all: build

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

build: configure
	$(CMAKE) --build $(BUILD_DIR)

test: build
	$(CMAKE) --build $(BUILD_DIR) --target test

benchmark: build
	./$(BUILD_DIR)/ae_benchmark

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
