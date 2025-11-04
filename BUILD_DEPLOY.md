# Pulse Load Balancer - Complete Build & Deployment Guide

## 🎯 Quick Start (5 Minutes)

```bash
# 1. Clone the repository
git clone https://github.com/yourusername/pulse.git
cd pulse

# 2. Build everything (automated)
chmod +x build.sh
./build.sh

# 3. Start test backends
./scripts/start-backends.sh

# 4. Start Pulse
./build/bin/pulse-core -p 8080 -d

# 5. Test it
curl http://localhost:8080
```

---

## 📋 Prerequisites

### System Requirements

- **OS**: Linux (Ubuntu 20.04+, Debian 11+, CentOS 8+, Fedora 35+)
- **CPU**: 2+ cores recommended (1 core minimum)
- **RAM**: 512MB minimum (2GB+ recommended for production)
- **Disk**: 100MB for binary, logs grow over time

### Build Dependencies

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libpthread-stubs0-dev \
    netcat

# CentOS/RHEL/Fedora
sudo dnf install -y \
    gcc \
    gcc-c++ \
    cmake \
    git \
    glibc-devel \
    nmap-ncat

# Arch Linux
sudo pacman -S base-devel cmake git
```

### Optional Dependencies

```bash
# For API module
wget https://go.dev/dl/go1.21.0.linux-amd64.tar.gz
sudo tar -C /usr/local -xzf go1.21.0.linux-amd64.tar.gz
export PATH=$PATH:/usr/local/go/bin

# For testing
sudo apt-get install -y valgrind apache2-utils  # Ubuntu
sudo dnf install -y valgrind httpd-tools        # CentOS
```

---

## 🔨 Build Instructions

### Option 1: Automated Build (Recommended)

```bash
# Clone and build
git clone https://github.com/yourusername/pulse.git
cd pulse
chmod +x build.sh
./build.sh

# This will:
# - Create build/ directory
# - Configure with CMake
# - Build all modules
# - Run test suite
# - Display results
```

Expected output:

```
╔════════════════════════════════════════════════════════════╗
║         Pulse Load Balancer - Build & Test                ║
╚════════════════════════════════════════════════════════════╝

[1/5] Creating build directory...
[2/5] Configuring with CMake...
[3/5] Building project...
[4/5] Running test suite...
[5/5] Build summary
✓ All tests passed!
```

---

### Option 2: Manual CMake Build

```bash
# 1. Create build directory
mkdir build
cd build

# 2. Configure (Release build)
cmake .. -DCMAKE_BUILD_TYPE=Release

# 3. Build
cmake --build . -- -j$(nproc)

# 4. Install (optional)
sudo cmake --install .
```

---

### Option 3: Debug Build

```bash
# Debug build with symbols
mkdir build-debug
cd build-debug
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .

# With AddressSanitizer (memory debugging)
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON
cmake --build .
```

---

### Option 4: Custom Build

```bash
# Build without tests
cmake .. -DBUILD_TESTS=OFF

# Build without API
cmake .. -DBUILD_API=OFF

# Custom install prefix
cmake .. -DCMAKE_INSTALL_PREFIX=/opt/pulse

# Cross-compile for ARM
cmake .. -DCMAKE_TOOLCHAIN_FILE=toolchain-arm64.cmake
```

---

## 🧪 Testing

### Run All Tests

```bash
cd build
ctest --output-on-failure
```

Expected output:

```
Test project /path/to/pulse/build
    Start 1: test-balancer
1/5 Test #1: test-balancer ..................   Passed    0.02 sec
    Start 2: test-listener
2/5 Test #2: test-listener ..................   Passed    0.01 sec
    Start 3: test-logger
3/5 Test #3: test-logger ....................   Passed    0.01 sec
    Start 4: test-reliability
4/5 Test #4: test-reliability ...............   Passed    2.34 sec
    Start 5: test-availability
5/5 Test #5: test-availability ..............   Passed    5.67 sec

100% tests passed, 0 tests failed out of 5
```

### Run Specific Tests

```bash
# Unit tests
./bin/test-balancer
./bin/test-listener
./bin/test-logger

# Integration tests
./bin/test-reliability
./bin/test-availability

# Verbose output
ctest -V
```

### Memory Testing

```bash
# Build with debug symbols
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .

# Run with Valgrind
valgrind --leak-check=full --show-leak-kinds=all ./bin/pulse-core
```

---

## 🚀 Deployment

### Local Development

```bash
# Terminal 1: Start test backends
while true; do echo -e "HTTP/1.1 200 OK\r\n\r\nBackend 1" | nc -l 9001 -q 1; done &
while true; do echo -e "HTTP/1.1 200 OK\r\n\r\nBackend 2" | nc -l 9002 -q 1; done &
while true; do echo -e "HTTP/1.1 200 OK\r\n\r\nBackend 3" | nc -l 9003 -q 1; done &

# Terminal 2: Start Pulse core
./build/bin/pulse-core -p 8080 -d

# Terminal 3: Start Pulse API (optional)
cd api
go run main.go

# Terminal 4: Test
curl http://localhost:8080
```

---

### Production Deployment

#### 1. Install Pulse

```bash
# Build release version
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build .
sudo cmake --install .
```

#### 2. Create Configuration

```bash
sudo mkdir -p /etc/pulse
sudo cat > /etc/pulse/config.yaml <<EOF
listen_port: 80
strategy: round_robin
health_check_interval: 5
health_check_timeout: 2

backends:
  - address: 10.0.1.10
    port: 8080
    weight: 1
  - address: 10.0.1.11
    port: 8080
    weight: 1
  - address: 10.0.1.12
    port: 8080
    weight: 2
EOF
```

#### 3. Create Systemd Service

```bash
sudo cat > /etc/systemd/system/pulse.service <<EOF
[Unit]
Description=Pulse Load Balancer
After=network.target

[Service]
Type=simple
User=pulse
Group=pulse
ExecStart=/usr/local/bin/pulse-core -c /etc/pulse/config.yaml
Restart=always
RestartSec=3
LimitNOFILE=65536

[Install]
WantedBy=multi-user.target
EOF
```

#### 4. Create User and Set Permissions

```bash
# Create pulse user
sudo useradd -r -s /bin/false pulse

# Set capabilities (bind to port 80 without root)
sudo setcap 'cap_net_bind_service=+ep' /usr/local/bin/pulse-core

# Create log directory
sudo mkdir -p /var/log/pulse
sudo chown pulse:pulse /var/log/pulse
```

#### 5. Start Service

```bash
# Reload systemd
sudo systemctl daemon-reload

# Enable on boot
sudo systemctl enable pulse

# Start service
sudo systemctl start pulse

# Check status
sudo systemctl status pulse

# View logs
sudo journalctl -u pulse -f
```

---

### Docker Deployment

#### Dockerfile

```dockerfile
FROM ubuntu:22.04

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libpthread-stubs0-dev \
    && rm -rf /var/lib/apt/lists/*

# Copy source
WORKDIR /app
COPY . .

# Build
RUN mkdir build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    cmake --build .

# Expose port
EXPOSE 8080

# Run
CMD ["./build/bin/pulse-core", "-p", "8080"]
```

#### Build and Run

```bash
# Build image
docker build -t pulse:latest .

# Run container
docker run -d \
  --name pulse \
  -p 8080:8080 \
  -v /path/to/config.yaml:/etc/pulse/config.yaml \
  pulse:latest

# Check logs
docker logs -f pulse
```

#### Docker Compose

```yaml
version: "3.8"

services:
  pulse:
    build: .
    ports:
      - "8080:8080"
    volumes:
      - ./config.yaml:/etc/pulse/config.yaml
    restart: unless-stopped
    deploy:
      resources:
        limits:
          cpus: "2"
          memory: 512M

  backend1:
    image: nginx:alpine
    ports:
      - "9001:80"

  backend2:
    image: nginx:alpine
    ports:
      - "9002:80"

  backend3:
    image: nginx:alpine
    ports:
      - "9003:80"
```

Run with:

```bash
docker-compose up -d
```

---

### Kubernetes Deployment

#### Deployment

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: pulse-lb
spec:
  replicas: 3
  selector:
    matchLabels:
      app: pulse-lb
  template:
    metadata:
      labels:
        app: pulse-lb
    spec:
      containers:
        - name: pulse
          image: pulse:latest
          ports:
            - containerPort: 8080
          resources:
            requests:
              cpu: 500m
              memory: 256Mi
            limits:
              cpu: 2000m
              memory: 512Mi
          livenessProbe:
            tcpSocket:
              port: 8080
            initialDelaySeconds: 5
            periodSeconds: 10
          readinessProbe:
            tcpSocket:
              port: 8080
            initialDelaySeconds: 5
            periodSeconds: 5
```

#### Service

```yaml
apiVersion: v1
kind: Service
metadata:
  name: pulse-lb-service
spec:
  type: LoadBalancer
  selector:
    app: pulse-lb
  ports:
    - protocol: TCP
      port: 80
      targetPort: 8080
```

Deploy:

```bash
kubectl apply -f deployment.yaml
kubectl apply -f service.yaml
kubectl get pods
kubectl get svc pulse-lb-service
```

---

## 📊 Monitoring

### Health Check

```bash
# Check if running
curl -f http://localhost:8080/health || echo "DOWN"

# Via API
curl http://localhost:8081/api/health
```

### Metrics

```bash
# Prometheus metrics
curl http://localhost:8081/metrics

# Example output:
# pulse_requests_total 12345
# pulse_backend_connections 42
# pulse_active_backends 3
```

### Logs

```bash
# Systemd logs
sudo journalctl -u pulse -f

# Docker logs
docker logs -f pulse

# Kubernetes logs
kubectl logs -f pulse-lb-xxxx
```

---

## 🔧 Configuration

### Command-Line Options

```bash
./pulse-core --help

Options:
  -p, --port PORT       Listen port (default: 8080)
  -c, --config FILE     Config file path (default: config.yaml)
  -d, --daemon          Run as daemon
  -v, --verbose         Verbose logging
  -h, --help            Show this help
```

### Configuration File (YAML)

```yaml
# /etc/pulse/config.yaml
listen_port: 8080
listen_address: "0.0.0.0"
strategy: round_robin # round_robin, least_conn, weighted, ip_hash, random

# Health checking
health_check_interval: 5 # seconds
health_check_timeout: 2 # seconds
health_check_type: tcp # tcp or http

# Logging
log_level: info # debug, info, warn, error
log_file: /var/log/pulse/pulse.log

# Performance
worker_threads: 4
max_connections: 10000
buffer_size: 8192

# Backends
backends:
  - address: 192.168.1.10
    port: 8080
    weight: 1

  - address: 192.168.1.11
    port: 8080
    weight: 1

  - address: 192.168.1.12
    port: 8080
    weight: 2 # This backend gets 2x traffic
```

---

## 🐛 Troubleshooting

### Build Errors

**Error**: `CMake not found`

```bash
# Install CMake
sudo apt-get install cmake  # Ubuntu
sudo dnf install cmake      # CentOS
```

**Error**: `pthread library not found`

```bash
# Install pthread
sudo apt-get install libpthread-stubs0-dev
```

**Error**: `Permission denied` when binding to port 80

```bash
# Option 1: Use sudo
sudo ./pulse-core -p 80

# Option 2: Set capabilities
sudo setcap 'cap_net_bind_service=+ep' ./pulse-core
```

### Runtime Errors

**Error**: `Cannot connect to backend`

```bash
# Check backends are running
netstat -tuln | grep 9001

# Check firewall
sudo iptables -L | grep 9001
```

**Error**: `Too many open files`

```bash
# Increase limits
ulimit -n 65536

# Permanent fix (add to /etc/security/limits.conf)
* soft nofile 65536
* hard nofile 65536
```

### Performance Issues

**Symptom**: High latency

```bash
# Check backend health
curl http://localhost:8081/api/backends

# Check system resources
top
vmstat 1
iostat -x 1
```

**Symptom**: Low throughput

```bash
# Increase worker threads in config
worker_threads: 8

# Increase connection limits
max_connections: 20000

# Check network limits
sysctl net.core.somaxconn
sudo sysctl -w net.core.somaxconn=4096
```

---

## 📈 Performance Tuning

### System Limits

```bash
# Increase file descriptors
sudo sysctl -w fs.file-max=1000000
sudo sysctl -w fs.nr_open=1000000

# TCP tuning
sudo sysctl -w net.core.somaxconn=4096
sudo sysctl -w net.ipv4.tcp_max_syn_backlog=8192
sudo sysctl -w net.ipv4.ip_local_port_range="1024 65535"
sudo sysctl -w net.ipv4.tcp_tw_reuse=1
```

### Pulse Configuration

```yaml
# High-performance config
worker_threads: 16 # Match CPU cores
max_connections: 50000 # Increase for high traffic
buffer_size: 16384 # Larger buffers for throughput
health_check_interval: 10 # Less frequent checks
```

---

## 🎓 Next Steps

1. **Read Documentation**: Check `ARCHITECTURE.md` for design details
2. **Run Tests**: Execute `ctest` to validate your build
3. **Review Results**: See `TEST_RESULTS.md` for test outcomes
4. **Deploy**: Follow production deployment guide above
5. **Monitor**: Set up metrics collection and alerts
6. **Scale**: Add more backends as traffic grows

---

## 📚 Additional Resources

- **README.md**: Project overview and quick start
- **ARCHITECTURE.md**: Detailed system design
- **ROADMAP.md**: Development roadmap
- **TEST_RESULTS.md**: Comprehensive test results
- **CMAKE_BUILD.md**: CMake build system details
- **CONTRIBUTING.md**: Contribution guidelines

---

## 📞 Support

- **Issues**: Open an issue on GitHub
- **Discussions**: Join GitHub Discussions
- **Documentation**: Check docs/ directory

---

**Happy Load Balancing! 🚀**
