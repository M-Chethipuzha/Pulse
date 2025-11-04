# Contributing to Pulse

Thank you for considering contributing to Pulse! This document provides guidelines for contributing.

## Development Setup

1. Clone the repository:

   ```bash
   git clone https://github.com/yourusername/pulse.git
   cd pulse
   ```

2. Install dependencies:

   - GCC or Clang compiler
   - Make
   - Go 1.21+ (for API module)
   - pthread library

3. Build the project:
   ```bash
   make all
   ```

## Project Structure

```
pulse/
├── core/       # C-based proxy engine
├── config/     # Configuration parser
├── health/     # Health checker
├── api/        # Go-based REST API
└── build/      # Build artifacts
```

## Coding Standards

### C Code

- Use 4 spaces for indentation
- Follow Linux kernel coding style
- Document all public functions
- Use descriptive variable names
- Add error handling for all system calls

### Go Code

- Follow standard Go conventions
- Use `gofmt` for formatting
- Add comments for exported functions
- Handle errors explicitly

## Making Changes

1. Create a feature branch:

   ```bash
   git checkout -b feature/your-feature-name
   ```

2. Make your changes and test thoroughly

3. Commit with descriptive messages:

   ```bash
   git commit -m "Add feature: description"
   ```

4. Push and create a pull request

## Testing

Run tests before submitting:

```bash
make test
```

## Pull Request Process

1. Update documentation if needed
2. Ensure all tests pass
3. Update the README.md if adding features
4. Request review from maintainers

## Reporting Issues

- Use GitHub Issues
- Provide detailed description
- Include steps to reproduce
- Mention your OS and compiler version

## Code of Conduct

- Be respectful and inclusive
- Focus on constructive feedback
- Help others learn and grow

## Questions?

Open an issue or reach out to the maintainers.
