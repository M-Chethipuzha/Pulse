# Makefile for pulse-health

CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread -I../include
LDFLAGS = -pthread

SRC_DIR = src
INC_DIR = include
BUILD_DIR = ../build
BIN_DIR = $(BUILD_DIR)/bin
OBJ_DIR = $(BUILD_DIR)/obj/health

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

# Target library
TARGET = $(BUILD_DIR)/lib/libpulse-health.a

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(BUILD_DIR)/lib
	ar rcs $@ $(OBJECTS)
	@echo "Built pulse-health -> $@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET)
	@echo "Cleaned pulse-health"

# Dependencies
$(OBJ_DIR)/checker.o: $(INC_DIR)/health_checker.h
