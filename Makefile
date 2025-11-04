# Root Makefile for Pulse Load Balancer
# Orchestrates builds across all modules

SUBDIRS = config health core api
BUILD_DIR = build
BIN_DIR = $(BUILD_DIR)/bin
LIB_DIR = $(BUILD_DIR)/lib

.PHONY: all clean test help $(SUBDIRS)

all: $(SUBDIRS)
	@echo ""
	@echo "✓ Pulse build complete!"
	@echo "  Binaries: $(BIN_DIR)/"
	@echo "  Libraries: $(LIB_DIR)/"

# Build each module
config:
	@echo ">>> Building pulse-config..."
	@$(MAKE) -C config

health:
	@echo ">>> Building pulse-health..."
	@$(MAKE) -C health

core: config health
	@echo ">>> Building pulse-core..."
	@$(MAKE) -C core

api:
	@echo ">>> Building pulse-api..."
	@$(MAKE) -C api

# Clean all modules
clean:
	@echo ">>> Cleaning all modules..."
	@for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done
	@rm -rf $(BUILD_DIR)
	@echo "✓ Clean complete"

# Run tests
test:
	@echo ">>> Running tests..."
	@echo "TODO: Implement test suite"

# Install binaries (optional)
install: all
	@echo ">>> Installing Pulse..."
	@mkdir -p /usr/local/bin
	@cp $(BIN_DIR)/pulse-core /usr/local/bin/
	@cp $(BIN_DIR)/pulse-api /usr/local/bin/
	@echo "✓ Installed to /usr/local/bin/"

# Show help
help:
	@echo "Pulse Load Balancer - Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  all      - Build all modules (default)"
	@echo "  config   - Build configuration module"
	@echo "  health   - Build health checker module"
	@echo "  core     - Build core proxy engine"
	@echo "  api      - Build REST API"
	@echo "  clean    - Clean all build artifacts"
	@echo "  test     - Run test suite"
	@echo "  install  - Install binaries to /usr/local/bin"
	@echo "  help     - Show this help message"
