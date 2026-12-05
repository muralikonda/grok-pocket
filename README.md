# Grok Pocket

> **Status**: Build-verified, not yet hardware-tested

A pocket push-to-talk voice device for Grok Bot on ESP32-S3 with microphone, speaker, round display, and battery.

[![Build Firmware](https://github.com/muralikonda/grok-pocket/actions/workflows/build.yml/badge.svg)](https://github.com/muralikonda/grok-pocket/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

## Features

- **Push-to-talk voice recording** at 16 kHz PCM
- **HTTPS upload** to configurable [grokbot-webhook-bridge](https://github.com/muralikonda/grokbot-webhook-bridge)
- **Audio playback** of Grok Bot responses through onboard speaker
- **Round-safe LVGL UI** showing status, transcript, and battery
- **Wi-Fi provisioning** via menuconfig or NVS
- **Deep sleep** on idle for battery conservation
- **Battery monitoring** with low-battery warnings (AXP2101 PMU)

## Supported Hardware

| Board | Display | Audio | PMU | Status |
|-------|---------|-------|-----|--------|
| [Waveshare ESP32-S3-Touch-AMOLED-1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm) | 466×466 AMOLED | ES8311 + ES7210 | AXP2101 | Primary |
| [Waveshare ESP32-S3-Touch-LCD-1.46](https://www.waveshare.com/esp32-s3-touch-lcd-1.46.htm) | 412×412 TFT | PCM5101 + PDM mic | - | Experimental |

### Hardware Purchase Links

- **Primary board**: [ESP32-S3-Touch-AMOLED-1.75C](https://www.waveshare.com/esp32-s3-touch-amoled-1.75c.htm) (~$35)
- **Alternative board**: [ESP32-S3-Touch-LCD-1.46B](https://www.waveshare.com/esp32-s3-touch-lcd-1.46b.htm) (~$25)
- **3.7V LiPo battery** with MX1.25 connector (optional)

## Architecture

```mermaid
graph TB
    subgraph Device["Grok Pocket Device"]
        MIC[Microphone<br/>ES7210/PDM] --> AUDIO[Audio Component]
        AUDIO --> I2S[I2S Bus]
        I2S --> CODEC[Codec<br/>ES8311/PCM5101]
        CODEC --> SPK[Speaker]
        
        BTN[BOOT Button] --> TOUCH[Touch Component]
        TOUCH --> |PTT Event| APP[Main App]
        
        APP --> |Record| AUDIO
        APP --> |Upload| NET[Network Component]
        APP --> |Display| UI[UI Component]
        
        NET --> |HTTPS POST| BRIDGE
        NET --> |Response| APP
        
        UI --> LVGL[LVGL]
        LVGL --> DISP[Display Driver<br/>CO5300/SPD2010]
        DISP --> LCD[Round LCD/AMOLED]
        
        PWR[Power Component] --> PMU[AXP2101 PMU]
        PMU --> BAT[Battery]
        PWR --> |Battery %| UI
    end
    
    subgraph Cloud["Bridge Server"]
        BRIDGE[grokbot-webhook-bridge]
        BRIDGE --> GROK[Grok Bot API]
        GROK --> TTS[Text-to-Speech]
    end
```

## Pinout Reference

### ESP32-S3-Touch-AMOLED-1.75C

Based on [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75C) and schematic.

| Function | GPIO | Notes |
|----------|------|-------|
| **Display (CO5300 QSPI)** | | |
| SCK | 38 | QSPI clock |
| D0-D3 | 4, 5, 6, 7 | QSPI data |
| CS | 12 | Chip select |
| RST | 1 | Reset |
| TE | 13 | Tearing effect |
| **Touch (CST9217 I2C)** | | |
| SDA | 15 | I2C data (shared bus) |
| SCL | 14 | I2C clock (shared bus) |
| INT | 11 | Interrupt |
| RST | 2 | Reset |
| **Audio (ES8311 + ES7210)** | | |
| MCLK | 16 | Master clock |
| BCLK | 9 | Bit clock |
| WS/LRCK | 45 | Word select |
| DOUT | 8 | ESP → ES8311 (speaker) |
| DIN | 10 | ES7210 → ESP (mic) |
| PA_EN | 46 | NS4150B amp enable |
| **Power (AXP2101)** | | |
| I2C Addr | 0x34 | On shared I2C bus |
| **Buttons** | | |
| BOOT | 0 | Push-to-talk |
| PWR | 3 | Power/wake |

### ESP32-S3-Touch-LCD-1.46

Based on [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.46).

| Function | GPIO | Notes |
|----------|------|-------|
| **Display (SPD2010 QSPI)** | | |
| SCK | 40 | QSPI clock |
| D0-D3 | 46, 45, 42, 41 | QSPI data |
| CS | 21 | Chip select |
| TE | 18 | Tearing effect |
| BL | 5 | Backlight PWM |
| RST | EXIO2 | Via TCA9554 |
| **Touch (SPD2010 I2C)** | | |
| SDA | 11 | I2C data |
| SCL | 10 | I2C clock |
| INT | 4 | Interrupt |
| RST | EXIO1 | Via TCA9554 |
| **Audio Output (PCM5101)** | | |
| BCK | 48 | Bit clock |
| LRCK | 38 | L/R clock |
| DIN | 47 | Audio data |
| **Audio Input (PDM Mic)** | | |
| SCK | 15 | Clock |
| WS | 2 | Word select |
| SD | 39 | Data |
| **Buttons** | | |
| BOOT | 0 | Push-to-talk |
| PWR | 6 | Power button |
| PWR_LATCH | 7 | Hold high to stay on |

## Building

### Prerequisites

Install ESP-IDF v5.2 or later:

```bash
mkdir -p ~/esp
cd ~/esp
git clone -b v5.2.2 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32s3
```

### Build Steps

```bash
# Clone this repository
git clone https://github.com/muralikonda/grok-pocket.git
cd grok-pocket

# Set up ESP-IDF
. ~/esp/esp-idf/export.sh

# Configure
idf.py menuconfig

# In menuconfig, set:
# - Grok Pocket Configuration → Target Board
# - Grok Pocket Configuration → Wi-Fi Configuration → SSID/Password
# - Grok Pocket Configuration → Bridge Endpoint → URL

# Build
idf.py build

# Flash (replace /dev/ttyUSB0 with your port)
idf.py -p /dev/ttyUSB0 flash

# Monitor serial output
idf.py -p /dev/ttyUSB0 monitor
```

### Configuration Options

| Option | Default | Description |
|--------|---------|-------------|
| `GROK_POCKET_BOARD` | AMOLED_175C | Target board selection |
| `GROK_POCKET_WIFI_SSID` | (empty) | WiFi network name |
| `GROK_POCKET_WIFI_PASSWORD` | (empty) | WiFi password |
| `GROK_POCKET_BRIDGE_URL` | example.com | Bridge endpoint URL |
| `GROK_POCKET_IDLE_TIMEOUT_SEC` | 60 | Seconds before deep sleep |
| `GROK_POCKET_AUDIO_SAMPLE_RATE` | 16000 | Recording sample rate |
| `GROK_POCKET_AUDIO_MAX_DURATION_SEC` | 30 | Max recording length |

## Bridge Protocol

The device communicates with [grokbot-webhook-bridge](https://github.com/muralikonda/grokbot-webhook-bridge) using this protocol:

### Request

```
POST /voice?device_id=grok-pocket-XXYYZZ HTTP/1.1
Host: your-bridge.example.com
Content-Type: audio/wav

<WAV file: 16kHz, 16-bit, mono PCM>
```

### Response

```json
{
  "reply_text": "Hello! How can I help you today?",
  "reply_audio": "<base64-encoded 16kHz 16-bit mono PCM>"
}
```

The `reply_audio` field is optional. If present, it will be played through the speaker after displaying the text.

## User Interface

The UI is designed for round displays with a safe circular viewing area:

| Screen | Description |
|--------|-------------|
| **Splash** | Logo on startup |
| **Connecting** | WiFi icon during connection |
| **Ready** | Microphone icon, "Press to talk" |
| **Recording** | Red pulsing circle, "Listening..." |
| **Uploading** | Upload icon, "Processing..." |
| **Playing** | Play icon during audio playback |
| **Reply** | Displays response text |
| **Error** | Warning icon with message |
| **Sleep** | Power icon before deep sleep |

Battery percentage is shown at the top of the screen (AXP2101 boards only).

## Roadmap

- [ ] Hardware testing on real boards
- [ ] Touchscreen center-tap for PTT (alternative to button)
- [ ] SmartConfig / BLE provisioning
- [ ] Wake word detection (offline)
- [ ] Multiple language support
- [ ] OTA firmware updates
- [ ] Encrypted NVS for credentials
- [ ] Voice activity detection improvements
- [ ] Circular waveform visualization
- [ ] Settings menu on touchscreen

## Project Structure

```
grok-pocket/
├── main/
│   ├── main.c              # Application entry point
│   ├── board_config.h      # Hardware pin definitions
│   └── Kconfig.projbuild   # Menuconfig options
├── components/
│   ├── audio/              # I2S recording/playback, codec drivers
│   ├── display/            # QSPI display drivers
│   ├── network/            # WiFi and HTTP client
│   ├── power/              # AXP2101 PMU driver
│   ├── touch/              # Button and touch input
│   └── ui/                 # LVGL user interface
├── .github/workflows/      # CI build configuration
├── sdkconfig.defaults      # Default SDK configuration
├── partitions.csv          # Flash partition table
├── CMakeLists.txt          # Build configuration
├── CONTRIBUTING.md         # Contribution guidelines
├── LICENSE                 # MIT License
└── README.md               # This file
```

## Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- [Waveshare](https://www.waveshare.com/) for the excellent ESP32-S3 development boards
- [Espressif](https://www.espressif.com/) for ESP-IDF and ESP32-S3
- [LVGL](https://lvgl.io/) for the graphics library
- [grokbot-webhook-bridge](https://github.com/muralikonda/grokbot-webhook-bridge) for the companion backend
