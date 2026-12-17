# Thin wrapper around CMake (GuayabaTUIEngine is fetched/configured by CMake).
CMAKE ?= cmake
BUILD_DIR ?= build

.PHONY: all configure build run clean

all: build

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

build: configure
	$(CMAKE) --build $(BUILD_DIR)

run: build
	./$(BUILD_DIR)/mafia_system

clean:
	rm -rf $(BUILD_DIR)
