#!/bin/bash
# Pulse Load Balancer - Quick Start Script

set -e

echo "======================================"
echo "  Pulse Load Balancer - Quick Start"
echo "======================================"
echo ""

# Check for required tools
echo "[1/5] Checking dependencies..."

if ! command -v gcc &> /dev/null; then
    echo "ERROR: GCC not found. Please install GCC."
    exit 1
fi

if ! command -v make &> /dev/null; then
    echo "ERROR: Make not found. Please install Make."
    exit 1
fi

if ! command -v go &> /dev/null; then
    echo "WARNING: Go not found. API module will be skipped."
    SKIP_API=1
else
    SKIP_API=0
fi

echo "✓ Dependencies OK"
echo ""

# Build the project
echo "[2/5] Building Pulse..."
make all

if [ $? -ne 0 ]; then
    echo "ERROR: Build failed"
    exit 1
fi

echo "✓ Build complete"
echo ""

# Download Go dependencies if needed
if [ $SKIP_API -eq 0 ]; then
    echo "[3/5] Downloading Go dependencies..."
    cd api
    go mod download
    cd ..
    echo "✓ Go dependencies ready"
else
    echo "[3/5] Skipping Go dependencies (Go not installed)"
fi
echo ""

# Create test backend servers script
echo "[4/5] Creating test backend servers script..."
cat > start_test_backends.sh << 'EOF'
#!/bin/bash
# Start simple test backend servers on ports 9001, 9002, 9003

echo "Starting test backend servers..."

# Simple HTTP server using netcat
for port in 9001 9002 9003; do
    echo "Starting backend on port $port"
    while true; do
        echo -e "HTTP/1.1 200 OK\r\nContent-Length: 39\r\n\r\nHello from backend server on port $port" | nc -l -p $port -q 1
    done &
done

echo "Test backends started on ports 9001, 9002, 9003"
echo "Press Ctrl+C to stop"
wait
EOF

chmod +x start_test_backends.sh
echo "✓ Test backend script created"
echo ""

# Summary
echo "[5/5] Setup complete!"
echo ""
echo "======================================"
echo "  Quick Start Guide"
echo "======================================"
echo ""
echo "1. Start test backends (in a separate terminal):"
echo "   ./start_test_backends.sh"
echo ""
echo "2. Start Pulse core:"
echo "   ./build/bin/pulse-core -p 8080"
echo ""
if [ $SKIP_API -eq 0 ]; then
    echo "3. Start Pulse API (in another terminal):"
    echo "   ./build/bin/pulse-api"
    echo ""
    echo "4. Test the load balancer:"
    echo "   curl http://localhost:8080"
    echo ""
    echo "5. Manage via API:"
    echo "   curl http://localhost:8081/api/backends"
else
    echo "3. Test the load balancer:"
    echo "   curl http://localhost:8080"
fi
echo ""
echo "======================================"
echo ""
