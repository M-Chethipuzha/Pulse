# Pulse CMake Build System

This directory contains the CMake build configuration for the Pulse load balancer.

## Quick Build

```bash
# From project root
mkdir build && cd build
cmake ..
cmake --build .
```

## Build Options

### Build Types

- **Release** (default): Optimized build (`-O3`)
- **Debug**: Debug build with symbols (`-g -O0`)

```bash
cmake -DCMAKE_BUILD_TYPE=Debug ..
cmake -DCMAKE_BUILD_TYPE=Release ..
```

### Optional Features

- **BUILD_TESTS**: Build test suite (default: ON)
- **BUILD_API**: Build Go API module (default: ON)
- **ENABLE_ASAN**: Enable AddressSanitizer for memory debugging (default: OFF)

```bash
# Build without tests
cmake -DBUILD_TESTS=OFF ..

# Build without API
cmake -DBUILD_API=OFF ..

# Enable AddressSanitizer
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON ..
```

## Running Tests

```bash
# All tests
ctest

# Verbose output
ctest -V

# Specific test
./bin/test-balancer
./bin/test-reliability
```

## Installation

```bash
# Install to system (requires sudo)
sudo cmake --install .

# Install to custom prefix
cmake --install . --prefix /usr/local
```

## Cross-Compilation

```bash
# For ARM64
cmake -DCMAKE_TOOLCHAIN_FILE=toolchain-arm64.cmake ..

# For embedded systems
cmake -DCMAKE_TOOLCHAIN_FILE=toolchain-embedded.cmake ..
```

## Output Structure

```
build/
├── bin/               # Executables
│   ├── pulse-core
│   ├── test-balancer
│   ├── test-listener
│   ├── test-logger
│   ├── test-reliability
│   └── test-availability
└── lib/               # Static libraries
    ├── libpulse-config.a
    ├── libpulse-health.a
    └── libpulse-core-lib.a
```

## Troubleshooting

### pthread not found

```bash
sudo apt-get install libpthread-stubs0-dev
```

### CMake version too old

```bash
# Install newer CMake
sudo apt-get install cmake
# or download from https://cmake.org/download/
```

### Compiler errors

Ensure you have GCC 7+ or Clang 5+:

```bash
gcc --version
clang --version
```
