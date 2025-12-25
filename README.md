# ESP32-H2 Zigbee Remote Controller for Home Assistant

A battery-powered, six-button Zigbee remote control built on ESP32-H2 that integrates with Home Assistant via Zigbee2MQTT. Designed for instant button response with ultra-low power consumption.

## Features

- **6 Independent Buttons**: Each button can trigger different Home Assistant actions/automations
- **Instant Response**: Zero-latency button press detection - works immediately without wake-up delays
- **Low Power Design**: Optimized for months of battery life using light sleep with GPIO wake
- **Zigbee End Device**: Connects seamlessly to Home Assistant via Zigbee2MQTT
- **Battery Monitoring**: Reports battery status to Home Assistant

## Project Status

**Current Phase**: Phase 2 - Button Input Implementation

- ✅ Phase 1: Basic functionality verified (Zigbee light example working)
- 🔄 Phase 2: Implementing 6-button GPIO input with debouncing
- ⏳ Phase 3: Zigbee remote control profile configuration
- ⏳ Phase 4: Power optimization (light sleep + GPIO wake)
- ⏳ Phase 5: Advanced features (battery monitoring, long-press)
- ⏳ Phase 6: Production refinement

## Quick Start

See [SETUP.md](SETUP.md) for complete installation and setup instructions.

```bash
# Navigate to project
cd remote/

# Build and flash
idf.py --preview set-target esp32h2
idf.py -p /dev/ttyACM1 flash monitor
```

## Documentation

- **[SETUP.md](SETUP.md)**: Complete setup guide from ESP-IDF installation to first flash
- **[PROJECT_GOALS.md](PROJECT_GOALS.md)**: Detailed project objectives, requirements, and implementation roadmap
- **[WARP.md](zigbee_examples/light_sample/HA_on_off_switch/WARP.md)**: Development context for WARP AI assistant

## Hardware Requirements

- ESP32-H2 development board
- 6 buttons (GPIO connected)
- Battery pack (size TBD based on power requirements)
- USB cable for programming

## Use Cases

Example button mappings:
- Button 1: Toggle living room lights
- Button 2: Activate "Movie Mode" scene
- Button 3: Toggle bedroom lights
- Button 4: "Good Night" routine (all lights off, lock doors)
- Button 5: Toggle kitchen lights
- Button 6: Emergency/panic button

## Key Design Goals

1. **Zero-latency button response**: Button must work on first press, not require wake-up
2. **Low power consumption**: Target >6 months battery life
3. **Reliable Zigbee communication**: >99% button press success rate
4. **Home Assistant integration**: Seamless event triggering for automations

## Technology Stack

- **Framework**: ESP-IDF 5.0+
- **MCU**: ESP32-H2 (RISC-V, 802.15.4 radio)
- **Protocol**: Zigbee 3.0 (Home Automation profile)
- **SDK**: ESP Zigbee SDK (~1.6.0)
- **Integration**: Zigbee2MQTT → Home Assistant

## License

See [LICENSE](LICENSE) file for details.
