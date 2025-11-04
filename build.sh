#!/bin/bash
# Pulse Build and Test Script

set -e

echo "╔════════════════════════════════════════════════════════════╗"
echo "║         Pulse Load Balancer - Build & Test                ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Check for CMake
if ! command -v cmake &> /dev/null; then
    echo -e "${RED}ERROR: CMake not found. Please install CMake 3.15 or higher.${NC}"
    exit 1
fi

# Create build directory
echo "[1/5] Creating build directory..."
mkdir -p build
cd build

# Configure
echo "[2/5] Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
echo "[3/5] Building project..."
cmake --build . -- -j$(nproc)

echo -e "${GREEN}✓ Build complete!${NC}"
echo ""

# Run tests
echo "[4/5] Running test suite..."
echo ""
ctest --output-on-failure

if [ $? -eq 0 ]; then
    echo ""
    echo -e "${GREEN}✓ All tests passed!${NC}"
else
    echo ""
    echo -e "${RED}✗ Some tests failed!${NC}"
    exit 1
fi

# Summary
echo ""
echo "[5/5] Build summary"
echo "╔════════════════════════════════════════════════════════════╗"
echo "║  Binaries:                                                 ║"
echo "║    - build/bin/pulse-core                                  ║"
echo "║    - build/bin/test-balancer                               ║"
echo "║    - build/bin/test-listener                               ║"
echo "║    - build/bin/test-logger                                 ║"
echo "║    - build/bin/test-reliability                            ║"
echo "║    - build/bin/test-availability                           ║"
echo "║                                                            ║"
echo "║  Libraries:                                                ║"
echo "║    - build/lib/libpulse-config.a                           ║"
echo "║    - build/lib/libpulse-health.a                           ║"
echo "║    - build/lib/libpulse-core-lib.a                         ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
echo "Quick start:"
echo "  ./bin/pulse-core -p 8080 -d"
echo ""
