# Contributing to Grok Pocket

Thank you for your interest in contributing to Grok Pocket! This document provides guidelines for contributing to the project.

## Development Setup

### Prerequisites

- [ESP-IDF v5.2+](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html)
- USB-C cable for flashing
- One of the supported boards (see README.md)

### Building Locally

```bash
# Clone the repository
git clone https://github.com/muralikonda/grok-pocket.git
cd grok-pocket

# Set up ESP-IDF environment
. $IDF_PATH/export.sh

# Configure for your board
idf.py menuconfig
# Navigate to: Grok Pocket Configuration → Target Board

# Build
idf.py build

# Flash
idf.py -p /dev/ttyUSB0 flash monitor
```

## Code Style

### C Code

- Use 4-space indentation
- Follow ESP-IDF coding style
- Prefix static functions and variables with `s_`
- Use meaningful names for functions and variables
- Add comments for complex logic
- Include SPDX license headers

### Commits

- Write clear, descriptive commit messages
- Use present tense ("Add feature" not "Added feature")
- Reference issues where applicable

### Pull Requests

1. Fork the repository
2. Create a feature branch from `main`
3. Make your changes
4. Run the build to verify no errors
5. Submit a pull request

## Project Structure

```
grok-pocket/
├── main/                    # Application entry point
├── components/
│   ├── audio/              # Audio recording and playback
│   ├── display/            # Display drivers (CO5300, SPD2010)
│   ├── network/            # WiFi and HTTP client
│   ├── power/              # Power management (AXP2101)
│   ├── touch/              # Touch and button input
│   └── ui/                 # LVGL user interface
├── config/                 # Configuration templates
├── docs/                   # Documentation
└── .github/workflows/      # CI/CD
```

## Adding a New Board

1. Add board configuration to `main/board_config.h`
2. Update `main/Kconfig.projbuild` with a new board choice
3. Implement any board-specific drivers in components
4. Test the build in CI by adding to the matrix in `.github/workflows/build.yml`
5. Update the README with hardware specs and pinout

## Testing

Since this firmware targets embedded hardware, testing is primarily:

1. **Build verification**: CI builds for all board configurations
2. **Hardware testing**: Manual testing on actual hardware
3. **Static analysis**: Use `idf.py check` for basic checks

When submitting hardware-tested changes, please note:
- Which board(s) you tested on
- Firmware version / commit hash
- Any specific test scenarios

## Reporting Issues

When reporting bugs, please include:

1. Board model and revision
2. Firmware version (commit hash)
3. Steps to reproduce
4. Expected vs actual behavior
5. Serial monitor logs if applicable

## License

By contributing, you agree that your contributions will be licensed under the MIT License.
