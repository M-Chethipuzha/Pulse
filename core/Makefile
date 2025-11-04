# Makefile for pulse-core

CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread -I../include
LDFLAGS = -pthread

SRC_DIR = src
INC_DIR = include
BUILD_DIR = ../build
BIN_DIR = $(BUILD_DIR)/bin
OBJ_DIR = $(BUILD_DIR)/obj/core

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

# Target binary
TARGET = $(BIN_DIR)/pulse-core

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Built pulse-core -> $@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	@echo "Cleaned pulse-core"

# Dependencies
$(OBJ_DIR)/listener.o: $(INC_DIR)/listener.h $(INC_DIR)/logger.h
$(OBJ_DIR)/event_loop.o: $(INC_DIR)/event_loop.h $(INC_DIR)/logger.h
$(OBJ_DIR)/balancer.o: $(INC_DIR)/balancer.h $(INC_DIR)/logger.h
$(OBJ_DIR)/proxy.o: $(INC_DIR)/proxy.h $(INC_DIR)/balancer.h $(INC_DIR)/event_loop.h $(INC_DIR)/logger.h
$(OBJ_DIR)/logger.o: $(INC_DIR)/logger.h
$(OBJ_DIR)/main.o: $(INC_DIR)/listener.h $(INC_DIR)/event_loop.h $(INC_DIR)/balancer.h $(INC_DIR)/proxy.h $(INC_DIR)/logger.h
