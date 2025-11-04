# Pulse — High-Performance Load Balancer

A lightweight, modular, event-driven reverse proxy and load balancer built from scratch.

## 🌐 Overview

**Pulse** is a high-performance reverse proxy that intelligently distributes incoming traffic across multiple backend servers. It supports multiple load-balancing algorithms and real-time configuration updates — built for efficiency, low latency, and modular extensibility.

## 🧱 Architecture

```
                    ┌───────────────────────────────┐
                    │         pulse-api              │
                    │ REST API for configuration     │
                    │ Exposes /config, /backends     │
                    └──────────────┬────────────────┘
                                   │
                                   ▼
 ┌───────────────────────────────┐   ┌───────────────────────────────┐
 │        pulse-core             │   │       pulse-health            │
 │ - Accepts client connections  │   │ - Monitors backend servers    │
 │ - Uses epoll for event I/O    │   │ - Sends periodic probes       │
 │ - Applies load-balancing algo │   │ - Updates health registry     │
 │ - Proxies data to backend     │   └───────────────────────────────┘
 │ - Handles retries & failover  │
 └──────────────┬────────────────┘
                │
                ▼
      ┌─────────────────────┐
      │   Backend Servers   │
      │  (HTTP, DB, APIs)   │
      └─────────────────────┘
```

## ⚙️ Core Modules

### 1. pulse-core (C)

Event-driven proxy engine with epoll-based async I/O

- Round Robin, Least Connections, Weighted Routing algorithms
- Reactor pattern for event handling
- Connection pooling and keep-alive support

### 2. pulse-config (C)

Configuration parser and validator

- YAML/JSON configuration support
- Hot reload capability
- CLI management interface

### 3. pulse-health (C)

Backend health monitoring

- Periodic TCP/HTTP health checks
- Graceful degradation for unhealthy nodes
- Exponential backoff for retries

### 4. pulse-api (Go)

REST API for dynamic reconfiguration

- Add/remove backends at runtime
- Change load-balancing strategies
- Prometheus metrics endpoint

## 🏗️ Build Instructions

```bash
# Build all modules
make all

# Run Pulse
make run

# Clean build artifacts
make clean

# Run tests
make test
```

## 📁 Project Structure

```
pulse/
├── core/          # Main proxy engine (C)
├── config/        # Configuration management (C)
├── health/        # Health checker (C)
├── api/           # REST API (Go)
├── build/         # Build artifacts and scripts
└── Makefile       # Root build orchestrator
```

## 🚀 Quick Start

1. Build the project:

   ```bash
   make all
   ```

2. Create a configuration file (`config.yaml`):

   ```yaml
   listeners:
     - port: 8080
       mode: http
   backends:
     - address: 10.0.0.2:8000
       weight: 2
     - address: 10.0.0.3:8000
       weight: 1
   strategy: round_robin
   health_check:
     interval: 5s
     timeout: 2s
   ```

3. Start Pulse:
   ```bash
   ./build/bin/pulse-core -c config.yaml
   ```

## 🔧 Configuration

See `docs/configuration.md` for detailed configuration options.

## 📊 Performance

Built for high-performance with:

- Epoll-based asynchronous I/O
- Zero-copy data transfer where possible
- Connection pooling and reuse
- Non-blocking architecture

## 🧪 Testing

```bash
# Run unit tests
make test

# Run integration tests
make test-integration

# Benchmark
make benchmark
```

## 📝 License

MIT License - See LICENSE file for details

## 🤝 Contributing

Contributions welcome! Please read CONTRIBUTING.md for guidelines.

---

**Status:** Active Development
**Language:** C (core), Go (API)
**Platform:** Linux (epoll-based)
