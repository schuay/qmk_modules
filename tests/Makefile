# Standalone test harness for the native_mouse module.
#
# Run with: make -C tests
#
# Compiles native_mouse.c against stub QMK headers + a mock layer that
# captures action_exec / host_mouse_send / raw_hid_send. No qmk_firmware
# build needed.

CXX      ?= g++
CC       ?= gcc
CXXFLAGS ?= -O2 -g -std=c++17 -Wall -Wextra
CFLAGS   ?= -O2 -g -std=c11 -Wall -Wextra

MODULE_DIR := ../native_mouse
INCLUDES   := -Istubs -I$(MODULE_DIR) -I.

# native_mouse.h enforces these at compile time; supply them so the
# module compiles cleanly in the test build.
DEFS := -DMOUSE_MAP_ENABLE -DKEYBOARD_SHARED_EP -DMOUSE_SHARED_EP

CXXFLAGS += $(INCLUDES) $(DEFS)
CFLAGS   += $(INCLUDES) $(DEFS)

LDFLAGS  := -lgtest -lgtest_main -pthread

OBJS := build/native_mouse.o build/mock_qmk.o build/test_native_mouse.o
BIN  := build/test_native_mouse

.PHONY: all run clean
all: run

run: $(BIN)
	./$(BIN)

$(BIN): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

build/native_mouse.o: $(MODULE_DIR)/native_mouse.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/mock_qmk.o: mock_qmk.cpp mock_qmk.h | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/test_native_mouse.o: test_native_mouse.cpp mock_qmk.h | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build
