# Makefile for pulse-api

BUILD_DIR = ../build
BIN_DIR = $(BUILD_DIR)/bin

TARGET = $(BIN_DIR)/pulse-api

.PHONY: all clean run

all: $(TARGET)

$(TARGET):
	@mkdir -p $(BIN_DIR)
	go build -o $@ main.go
	@echo "Built pulse-api -> $@"

clean:
	rm -f $(TARGET)
	@echo "Cleaned pulse-api"

run:
	go run main.go

deps:
	go mod download
	@echo "Downloaded Go dependencies"
