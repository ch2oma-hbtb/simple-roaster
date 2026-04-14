# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Hot Air OS - A firmware for controlling a hot air coffee roaster. Runs on an STM32F103C6 "Blue Pill" board using the Arduino framework via PlatformIO.

## Build Commands

```bash
# Build firmware
pio run

# Upload to board (requires ST-Link programmer)
pio run --target upload

# Serial monitor (for Artisan/Cropster data output)
pio device monitor
```

## Hardware Architecture

**MCU:** STM32F103C6 (Blue Pill) - uses ST-Link for programming

**Temperature Sensors (MAX6675 thermocouples via SPI):**
- Bean Temp (BT): CS on PA4
- Environment Temp (ET): CS on PA3
- Shared SPI: CLK=PA5, DO=PA6

**Display:** SSD1306 128x64 OLED via I2C (PB6=SCL, PB7=SDA, address 0x3C)

**Controls:**
- Fan relay: PA1 (active HIGH)
- Button: PB0 (internal pull-up, active LOW to toggle roast state)

## Data Output Format

Serial output at 115200 baud for Artisan/Cropster integration:
```
<time_seconds>,<ET>,<BT>
```

## Key Behavior

- Button toggles between IDLE and ROASTING states
- ROASTING state turns on the fan relay
- Sensors read every 500ms
- Display shows status bar and both temperatures