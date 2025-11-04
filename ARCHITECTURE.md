# Pulse Load Balancer - Architecture

## System Overview

Pulse is a high-performance, event-driven load balancer built with a modular architecture. It demonstrates production-grade systems programming with emphasis on scalability, reliability, and maintainability.

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                         Pulse System                         │
├─────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌───────────────┐         ┌──────────────┐                │
│  │   REST API    │◄────────┤  Admin/CLI   │                │
│  │   (Go:8081)   │         └──────────────┘                │
│  └───────┬───────┘                                          │
│          │                                                   │
│          ▼                                                   │
│  ┌───────────────────────────────────────────┐             │
│  │          Configuration Manager            │             │
│  │  - Strategy selection                     │             │
│  │  - Backend management                     │             │
│  │  - Hot reload                             │             │
│  └───────┬───────────────────────────────────┘             │
│          │                                                   │
│          ▼                                                   │
│  ┌───────────────────────────────────────────┐             │
│  │           Core Proxy Engine               │             │
│  │  ┌─────────────────────────────────────┐  │             │
│  │  │       Event Loop (epoll)            │  │             │
│  │  │  - Edge-triggered notifications     │  │             │
│  │  │  - Non-blocking I/O                 │  │             │
│  │  └──────────┬──────────────────────────┘  │             │
│  │             │                              │             │
│  │  ┌──────────▼──────────┐                  │             │
│  │  │  Listener (TCP)     │                  │             │
│  │  │  - Accept loop      │                  │             │
│  │  │  - Client sockets   │                  │             │
│  │  └──────────┬──────────┘                  │             │
│  │             │                              │             │
│  │  ┌──────────▼──────────────────────────┐  │             │
│  │  │        Load Balancer               │  │             │
│  │  │  - Round Robin                     │  │             │
│  │  │  - Least Connections               │  │             │
│  │  │  - Weighted                        │  │             │
│  │  │  - IP Hash                         │  │             │
│  │  └──────────┬─────────────────────────┘  │             │
│  │             │                              │             │
│  │  ┌──────────▼──────────────────────────┐  │             │
│  │  │       Proxy Connections            │  │             │
│  │  │  - Bidirectional forwarding        │  │             │
│  │  │  - Buffer management               │  │             │
│  │  │  - Connection pooling              │  │             │
│  │  └────────────────────────────────────┘  │             │
│  └───────────────────────────────────────────┘             │
│                                                               │
│  ┌───────────────────────────────────────────┐             │
│  │         Health Checker                    │             │
│  │  - Periodic TCP/HTTP probes              │             │
│  │  - Failure threshold                      │             │
│  │  - Status callbacks                       │             │
│  └───────────────────────────────────────────┘             │
│                                                               │
│  ┌───────────────────────────────────────────┐             │
│  │         Logging Subsystem                 │             │
│  │  - Async logging thread                   │             │
│  │  - Ring buffer                            │             │
│  │  - Multiple log levels                    │             │
│  └───────────────────────────────────────────┘             │
│                                                               │
└───────────────────────┬───────────────────────────────────┘
                        │
                        ▼
         ┌──────────────────────────────┐
         │     Backend Servers          │
         │  ┌──────┐ ┌──────┐ ┌──────┐ │
         │  │ :9001│ │ :9002│ │ :9003│ │
         │  └──────┘ └──────┘ └──────┘ │
         └──────────────────────────────┘
```

## Data Flow

### Request Processing Flow

1. **Client Connection**

   ```
   Client → Listener → Event Loop → Accept Connection
   ```

2. **Backend Selection**

   ```
   Event Loop → Balancer → Strategy Selection → Backend
   ```

3. **Data Forwarding**

   ```
   Client → Proxy Buffer → Backend
   Backend → Proxy Buffer → Client
   ```

4. **Health Monitoring**
   ```
   Health Checker Thread → TCP/HTTP Probe → Update Status → Notify Balancer
   ```

## Component Details

### 1. Event Loop (Reactor Pattern)

**File:** `core/src/event_loop.c`

- Uses Linux `epoll` for scalable I/O multiplexing
- Edge-triggered mode for efficiency
- Callback-based event dispatching
- Handles thousands of concurrent connections

**Key Operations:**

- `epoll_create1()` - Initialize epoll instance
- `epoll_ctl()` - Register/modify file descriptors
- `epoll_wait()` - Wait for events

### 2. Load Balancer (Strategy Pattern)

**File:** `core/src/balancer.c`

Implements multiple algorithms:

| Strategy          | Use Case            | Complexity |
| ----------------- | ------------------- | ---------- |
| Round Robin       | Equal distribution  | O(1)       |
| Least Connections | Load-based          | O(n)       |
| Weighted          | Priority routing    | O(n)       |
| IP Hash           | Session affinity    | O(1)       |
| Random            | Simple distribution | O(1)       |

### 3. Proxy Engine

**File:** `core/src/proxy.c`

- Manages client ↔ backend connections
- Bidirectional data transfer
- Buffer management (8KB default)
- Connection state tracking

**States:**

- CONNECTING: Backend connection in progress
- CONNECTED: Active proxy session
- CLOSING: Graceful shutdown
- CLOSED: Cleaned up

### 4. Health Checker (Observer Pattern)

**File:** `health/src/checker.c`

- Separate thread for non-blocking checks
- Configurable intervals and timeouts
- Failure threshold before marking unhealthy
- Callback notifications on state changes

**Check Types:**

- TCP: Socket connection test
- HTTP: GET request with 200 status validation

### 5. Configuration Parser

**File:** `config/src/parser.c`

- Simple YAML parser (can be replaced with libyaml)
- Validates all configuration values
- Supports hot reload (planned)

### 6. REST API (Facade Pattern)

**File:** `api/main.go`

- Gorilla Mux router
- JSON request/response
- CRUD operations for backends
- Prometheus metrics export

## Design Patterns Applied

### 1. Reactor Pattern

**Purpose:** Handle multiple I/O operations efficiently
**Implementation:** Event loop with epoll
**Benefits:** High scalability, low latency

### 2. Strategy Pattern

**Purpose:** Swappable load balancing algorithms
**Implementation:** Function pointers in balancer
**Benefits:** Extensibility, runtime selection

### 3. Observer Pattern

**Purpose:** Health status notifications
**Implementation:** Callbacks from health checker
**Benefits:** Decoupling, event-driven updates

### 4. Factory Pattern

**Purpose:** Create connection handlers
**Implementation:** Connection creation based on protocol
**Benefits:** Abstraction, maintainability

### 5. Facade Pattern

**Purpose:** Unified management interface
**Implementation:** REST API wrapper
**Benefits:** Simplicity, hiding complexity

## Performance Considerations

### 1. Non-Blocking I/O

- All sockets set to `O_NONBLOCK`
- No blocking system calls in event loop
- `EAGAIN`/`EWOULDBLOCK` handling

### 2. Edge-Triggered Epoll

- More efficient than level-triggered
- Reduces system call overhead
- Requires proper buffer draining

### 3. Zero-Copy (Future)

- `sendfile()` for static content
- `splice()` for proxy forwarding
- Memory-mapped I/O

### 4. Buffer Management

- Pre-allocated buffers
- Reusable buffer pools (planned)
- Configurable sizes

### 5. Thread Model

- Main thread: Event loop
- Health checker: Separate thread
- Async logging: Separate thread
- Future: Thread pool for CPU-intensive tasks

## Scalability

### Vertical Scaling

- Efficient memory usage
- CPU cache-friendly data structures
- Lock-free where possible

### Horizontal Scaling

- Stateless design
- Multiple instances behind DNS
- Shared backend pool

## Security Considerations

### Current

- Input validation
- Buffer overflow protection
- Resource limits

### Planned

- TLS termination
- Access control lists
- Rate limiting
- DDoS protection

## Monitoring & Observability

### Metrics

- Connection count
- Request rate
- Backend health
- Latency percentiles

### Logging

- Access logs
- Error logs
- Health check logs
- Audit logs

### Prometheus Integration

- `/metrics` endpoint
- Counter, Gauge, Histogram metrics
- Standard naming conventions

## Deployment Architecture

```
┌─────────────────────────────────────────────┐
│              Load Balancer (DNS)            │
└────────────┬─────────────┬──────────────────┘
             │             │
    ┌────────▼──────┐ ┌───▼───────────┐
    │  Pulse-1      │ │  Pulse-2      │
    │  Active       │ │  Standby      │
    └────────┬──────┘ └───┬───────────┘
             │             │
    ┌────────▼─────────────▼───────────┐
    │       Backend Pool                │
    │  [App1] [App2] [App3] [App4]     │
    └───────────────────────────────────┘
```

## File Structure

```
pulse/
├── core/           # C-based proxy engine
│   ├── include/    # Public headers
│   ├── src/        # Implementation
│   └── Makefile
├── config/         # Configuration parser
│   ├── include/
│   ├── src/
│   └── Makefile
├── health/         # Health checker
│   ├── include/
│   ├── src/
│   └── Makefile
├── api/            # Go REST API
│   ├── main.go
│   ├── go.mod
│   └── Makefile
├── build/          # Build artifacts
│   ├── bin/        # Binaries
│   ├── lib/        # Libraries
│   └── obj/        # Object files
└── Makefile        # Root build orchestrator
```

## Build System

```makefile
# Hierarchical build
Root Makefile
    ├─► config/Makefile  → libpulse-config.a
    ├─► health/Makefile  → libpulse-health.a
    ├─► core/Makefile    → pulse-core
    └─► api/Makefile     → pulse-api
```

---

**Next Steps:** See [ROADMAP.md](ROADMAP.md) for development phases and [CONTRIBUTING.md](CONTRIBUTING.md) for contribution guidelines.
