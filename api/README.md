# Pulse API

REST API for dynamic configuration and management of the Pulse load balancer.

## Endpoints

### Backends Management

- `GET /api/backends` - List all backends
- `POST /api/backends` - Add a new backend
- `DELETE /api/backends/{address}/{port}` - Remove a backend

### Configuration

- `GET /api/config` - Get current configuration
- `PUT /api/config/strategy` - Update load balancing strategy

### Monitoring

- `GET /api/health` - API health check
- `GET /metrics` - Prometheus metrics

## Example Usage

### Add a backend

```bash
curl -X POST http://localhost:8081/api/backends \
  -H "Content-Type: application/json" \
  -d '{"address": "10.0.0.5", "port": 8000, "weight": 2}'
```

### List backends

```bash
curl http://localhost:8081/api/backends
```

### Change strategy

```bash
curl -X PUT http://localhost:8081/api/config/strategy \
  -H "Content-Type: application/json" \
  -d '{"strategy": "least_connections"}'
```

### Remove a backend

```bash
curl -X DELETE http://localhost:8081/api/backends/10.0.0.5/8000
```

### Get metrics

```bash
curl http://localhost:8081/metrics
```

## Building

```bash
go build -o ../build/bin/pulse-api
```

## Running

```bash
# Default port 8081
./pulse-api

# Custom port
API_PORT=9090 ./pulse-api
```
