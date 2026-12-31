# Compiler
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17

BUILD_DIR = build
BIN_DIR = bin
# Ports 6379 and 6380 may already be running other Redis servers.
PORT ?= 6381
DATA_DIR ?= data

CLIENT_SRCS := $(wildcard Client/*.cpp)
SERVER_SRCS := $(wildcard src/*.cpp)
CLIENT_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CLIENT_SRCS))
SERVER_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SERVER_SRCS))

CLIENT = $(BIN_DIR)/my_redis_cli
SERVER = $(BIN_DIR)/my_redis_server

.PHONY: all client server run run-client run-server test clean rebuild
all: client server
client: $(CLIENT)
server: $(SERVER)

# Keep both main.cpp object files separate. Track header changes too.
$(BUILD_DIR)/%.o: %.cpp
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(CLIENT): $(CLIENT_OBJS)
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ -lreadline $(LDLIBS)

$(SERVER): $(SERVER_OBJS)
	mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ -pthread $(LDLIBS)

-include $(CLIENT_OBJS:.o=.d) $(SERVER_OBJS:.o=.d)

run-server: server
	mkdir -p "$(DATA_DIR)"
	cd "$(DATA_DIR)" && exec "$(abspath $(SERVER))" $(PORT)

run-client: client
	"$(CLIENT)" -p $(PORT)

run: run-client

test: all
	BIN_DIR="$(BIN_DIR)" python3 tests/integration.py

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

rebuild:
	$(MAKE) clean
	$(MAKE) all
