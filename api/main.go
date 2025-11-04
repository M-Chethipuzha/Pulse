package main

import (
	"encoding/json"
	"fmt"
	"log"
	"net/http"
	"os"
	"time"

	"github.com/gorilla/mux"
)

// Backend represents a backend server
type Backend struct {
	Address string `json:"address"`
	Port    int    `json:"port"`
	Weight  int    `json:"weight"`
	Healthy bool   `json:"healthy"`
}

// Config represents the load balancer configuration
type Config struct {
	ListenerPort int       `json:"listener_port"`
	Strategy     string    `json:"strategy"`
	Backends     []Backend `json:"backends"`
}

var globalConfig Config

// GetBackends returns all backends
func GetBackends(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(globalConfig.Backends)
}

// AddBackend adds a new backend
func AddBackend(w http.ResponseWriter, r *http.Request) {
	var backend Backend
	err := json.NewDecoder(r.Body).Decode(&backend)
	if err != nil {
		http.Error(w, err.Error(), http.StatusBadRequest)
		return
	}

	// Validate backend
	if backend.Address == "" || backend.Port <= 0 || backend.Port > 65535 {
		http.Error(w, "Invalid backend configuration", http.StatusBadRequest)
		return
	}

	// Set default weight if not specified
	if backend.Weight <= 0 {
		backend.Weight = 1
	}

	backend.Healthy = true
	globalConfig.Backends = append(globalConfig.Backends, backend)

	log.Printf("Added backend: %s:%d (weight: %d)\n", backend.Address, backend.Port, backend.Weight)

	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(http.StatusCreated)
	json.NewEncoder(w).Encode(backend)
}

// RemoveBackend removes a backend
func RemoveBackend(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	address := vars["address"]
	port := vars["port"]

	found := false
	newBackends := []Backend{}

	for _, backend := range globalConfig.Backends {
		if backend.Address == address && fmt.Sprintf("%d", backend.Port) == port {
			found = true
			log.Printf("Removed backend: %s:%s\n", address, port)
			continue
		}
		newBackends = append(newBackends, backend)
	}

	if !found {
		http.Error(w, "Backend not found", http.StatusNotFound)
		return
	}

	globalConfig.Backends = newBackends

	w.WriteHeader(http.StatusNoContent)
}

// GetConfig returns the current configuration
func GetConfig(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(globalConfig)
}

// UpdateStrategy changes the load balancing strategy
func UpdateStrategy(w http.ResponseWriter, r *http.Request) {
	var request struct {
		Strategy string `json:"strategy"`
	}

	err := json.NewDecoder(r.Body).Decode(&request)
	if err != nil {
		http.Error(w, err.Error(), http.StatusBadRequest)
		return
	}

	// Validate strategy
	validStrategies := []string{"round_robin", "least_connections", "weighted", "random", "ip_hash"}
	valid := false
	for _, s := range validStrategies {
		if request.Strategy == s {
			valid = true
			break
		}
	}

	if !valid {
		http.Error(w, "Invalid strategy", http.StatusBadRequest)
		return
	}

	globalConfig.Strategy = request.Strategy
	log.Printf("Changed strategy to: %s\n", request.Strategy)

	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]string{"strategy": request.Strategy})
}

// HealthCheck endpoint for the API itself
func HealthCheck(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(map[string]string{
		"status": "healthy",
		"time":   time.Now().Format(time.RFC3339),
	})
}

// GetMetrics returns Prometheus-compatible metrics
func GetMetrics(w http.ResponseWriter, r *http.Request) {
	w.Header().Set("Content-Type", "text/plain")

	metrics := fmt.Sprintf(`# HELP pulse_backends_total Total number of backends
# TYPE pulse_backends_total gauge
pulse_backends_total %d

# HELP pulse_backends_healthy Number of healthy backends
# TYPE pulse_backends_healthy gauge
pulse_backends_healthy %d

# HELP pulse_api_up API service status
# TYPE pulse_api_up gauge
pulse_api_up 1
`,
		len(globalConfig.Backends),
		countHealthyBackends(),
	)

	fmt.Fprint(w, metrics)
}

func countHealthyBackends() int {
	count := 0
	for _, backend := range globalConfig.Backends {
		if backend.Healthy {
			count++
		}
	}
	return count
}

// LoggingMiddleware logs all requests
func LoggingMiddleware(next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		start := time.Now()
		log.Printf("%s %s %s", r.Method, r.RequestURI, r.RemoteAddr)
		next.ServeHTTP(w, r)
		log.Printf("Request completed in %v", time.Since(start))
	})
}

func main() {
	// Initialize default configuration
	globalConfig = Config{
		ListenerPort: 8080,
		Strategy:     "round_robin",
		Backends: []Backend{
			{Address: "127.0.0.1", Port: 9001, Weight: 1, Healthy: true},
			{Address: "127.0.0.1", Port: 9002, Weight: 1, Healthy: true},
			{Address: "127.0.0.1", Port: 9003, Weight: 1, Healthy: true},
		},
	}

	router := mux.NewRouter()
	router.Use(LoggingMiddleware)

	// API routes
	router.HandleFunc("/api/backends", GetBackends).Methods("GET")
	router.HandleFunc("/api/backends", AddBackend).Methods("POST")
	router.HandleFunc("/api/backends/{address}/{port}", RemoveBackend).Methods("DELETE")
	router.HandleFunc("/api/config", GetConfig).Methods("GET")
	router.HandleFunc("/api/config/strategy", UpdateStrategy).Methods("PUT")
	router.HandleFunc("/api/health", HealthCheck).Methods("GET")
	router.HandleFunc("/metrics", GetMetrics).Methods("GET")

	// Get port from environment or use default
	port := os.Getenv("API_PORT")
	if port == "" {
		port = "8081"
	}

	log.Printf("Starting Pulse API server on port %s\n", port)
	log.Fatal(http.ListenAndServe(":"+port, router))
}
