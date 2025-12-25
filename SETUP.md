# ESP32-H2 Zigbee Home Assistant Controller - Setup Guide

This document details the complete setup process for developing ESP32-H2 Zigbee applications that integrate with Home Assistant via Zigbee2MQTT.

## Prerequisites

- **Hardware**: ESP32-H2 development board with USB connection
- **OS**: Manjaro Linux (or any Linux distribution)
- **Home Assistant**: Running instance with Zigbee2MQTT integration configured
- **Shell**: zsh (or bash)

## Initial Development Environment Setup

### 1. Install ESP-IDF

ESP-IDF (Espressif IoT Development Framework) is required to build and flash ESP32 applications.

**Installation location:**
```bash
/opt/esp/esp-idf
```

**Clone ESP-IDF** (if not already done):
```bash
sudo mkdir -p /opt/esp
cd /opt/esp
sudo git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
sudo ./install.sh esp32h2
```

### 2. Configure Shell Environment

Add ESP-IDF to your shell startup file so the toolchain is available in every terminal session.

**For zsh** (add to `~/.zshrc`):
```bash
source /opt/esp/esp-idf/export.sh
```

**For bash** (add to `~/.bashrc`):
```bash
source /opt/esp/esp-idf/export.sh
```

**Apply changes:**
```bash
source ~/.zshrc  # or source ~/.bashrc
```

**Verify installation:**
```bash
idf.py --version
```

## Hardware Setup

### Identifying Your ESP32-H2 Device

When you plug in your ESP32-H2 via USB, it will appear as a serial device.

**List all connected serial devices:**
```bash
ls -l /dev/ttyACM* 2>/dev/null
```

**Method to identify your specific ESP32-H2:**
1. Run the command above and note the devices listed
2. Unplug your ESP32-H2
3. Run the command again
4. The device that disappeared is your ESP32-H2

**Common device names:**
- `/dev/ttyACM0`
- `/dev/ttyACM1`
- `/dev/ttyUSB0`

**Note:** Throughout this guide, replace `PORT` with your actual device path (e.g., `/dev/ttyACM1`)

## Project Structure

```
esp32h2-zigbee-ha-controller/
├── hello_world/              # Initial "Hello World" test project
├── zigbee_examples/          # Example Zigbee applications from ESP-IDF
│   └── light_sample/
│       ├── HA_on_off_light/  # End Device: Zigbee light bulb
│       └── HA_on_off_switch/ # Coordinator: Zigbee switch controller
└── remote/                   # Your working project (copied from HA_on_off_light)
```

## Testing With the Light Example

Before building your custom project, it's recommended to verify everything works with the provided example.

### 1. Navigate to the Light Example

```bash
cd /path/to/esp32h2-zigbee-ha-controller/zigbee_examples/light_sample/HA_on_off_light
```

### 2. Set Target Chip

```bash
idf.py --preview set-target esp32h2
```

### 3. Erase Flash (Recommended)

This ensures a clean slate, especially when switching between projects:

```bash
idf.py -p PORT erase-flash
```

Replace `PORT` with your device (e.g., `/dev/ttyACM1`)

### 4. Build and Flash

```bash
idf.py -p PORT flash monitor
```

**What this does:**
- `flash`: Compiles the code and writes it to the ESP32-H2
- `monitor`: Opens a serial console to view log output

**Exit the monitor:** Press `Ctrl-]`

### 5. Expected Output

You should see logs similar to:

```
I (548) ESP_ZB_ON_OFF_LIGHT: Initialize Zigbee stack
I (558) ESP_ZB_ON_OFF_LIGHT: Device started up in factory-reset mode
I (578) ESP_ZB_ON_OFF_LIGHT: Start network steering
I (3558) ESP_ZB_ON_OFF_LIGHT: Joined network successfully (Extended PAN ID: ..., PAN ID: 0x399b, Channel:11)
I (10238) ESP_ZB_ON_OFF_LIGHT: Received message: endpoint(10), cluster(0x6), attribute(0x0), data size(1)
I (10238) ESP_ZB_ON_OFF_LIGHT: Light sets to On
```

## Integrating with Home Assistant

### Pairing Process

1. **Put Zigbee2MQTT in pairing mode** (if not already)
   - In Home Assistant, go to: **Settings → Devices & Services → Zigbee2MQTT**
   - Click "Permit join" or enable pairing mode

2. **The ESP32-H2 automatically searches for networks**
   - After flashing, it starts in factory-reset mode
   - It will scan all Zigbee channels and attempt to join

3. **Device appears in Home Assistant**
   - Device name: **ESPRESSIF**
   - Model: **esp32h2** (or target chip name)
   - Type: **Light** (on/off switch)

### Testing the Integration

1. **Locate the device** in Home Assistant
   - Navigate to **Settings → Devices & Services → Zigbee2MQTT → Devices**
   - Find the "ESPRESSIF" device

2. **Control the LED**
   - Toggle the switch in the Home Assistant UI
   - The LED on GPIO8 should turn on/off
   - Monitor logs show: `Light sets to On` / `Light sets to Off`

### Key Device Details

- **Zigbee Role**: End Device (ZED - Zigbee End Device)
- **Device Type**: HA On/Off Light
- **Endpoint**: 10
- **Cluster**: 0x6 (On/Off)
- **LED GPIO**: 8 (default)
- **Supported Channels**: All (auto-detects network channel)

## Creating Your Custom Project

Now that you've verified the example works, you can use it as a base for your own project.

### 1. Copy the Working Example

```bash
cd /path/to/esp32h2-zigbee-ha-controller
cp -r zigbee_examples/light_sample/HA_on_off_light ./remote
cd remote
```

### 2. Customize for Your Needs

**Key files to modify:**

- `main/esp_zb_light.h` - Zigbee configuration (endpoint, channel, device info)
- `main/esp_zb_light.c` - Main application logic and message handling
- `main/light_driver.h` - Hardware GPIO configuration
- `main/light_driver.c` - LED control implementation
- `CMakeLists.txt` - Project name and build settings

### 3. Build Your Custom Project

```bash
idf.py --preview set-target esp32h2
idf.py -p PORT erase-flash
idf.py -p PORT flash monitor
```

## Common Development Commands

### Building
```bash
idf.py build                    # Build only (no flash)
```

### Flashing
```bash
idf.py -p PORT flash           # Flash without monitor
idf.py -p PORT flash monitor   # Flash and open monitor
```

### Monitoring
```bash
idf.py -p PORT monitor         # Monitor serial output only
```

### Cleaning
```bash
idf.py fullclean               # Remove all build artifacts
```

### Configuration
```bash
idf.py menuconfig              # Open configuration menu
```

## Troubleshooting

### Device Not Found

```bash
ls -l /dev/ttyACM* /dev/ttyUSB*
```

**If no devices appear:**
- Check USB connection
- Try a different USB cable (some cables are power-only)
- Check if you need to add your user to the `dialout` group:
  ```bash
  sudo usermod -a -G dialout $USER
  # Log out and log back in
  ```

### Flash Fails with Permission Error

```bash
sudo chmod 666 /dev/ttyACM1  # Replace with your device
```

Or permanently fix by adding udev rules.

### Device Won't Join Network

- Ensure Zigbee2MQTT is in pairing mode
- Check that your Zigbee coordinator is powered and functioning
- Try erasing flash and reflashing: `idf.py -p PORT erase-flash`
- Check the channel - Zigbee2MQTT and your device must use compatible channels

### Build Errors

```bash
idf.py fullclean
idf.py --preview set-target esp32h2
idf.py build
```

### Monitor Shows Garbled Output

- Check baud rate (should be 115200 by default)
- Try: `idf.py -p PORT -b 115200 monitor`

## Next Steps

Now that you have a working Zigbee End Device:

1. **Modify GPIO pins** to control different hardware
2. **Add more Zigbee clusters** (e.g., level control, color control)
3. **Implement sensors** (temperature, motion, etc.)
4. **Add multiple endpoints** for complex devices
5. **Customize device attributes** (manufacturer name, model ID)

## Additional Resources

- [ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [ESP Zigbee SDK Documentation](https://docs.espressif.com/projects/esp-zigbee-sdk/)
- [ESP Zigbee SDK GitHub](https://github.com/espressif/esp-zigbee-sdk)
- [Zigbee Specification](https://zigbeealliance.org/)
- [Home Assistant Zigbee2MQTT](https://www.zigbee2mqtt.io/)

## Summary of Your Setup

✅ **ESP-IDF installed**: `/opt/esp/esp-idf`  
✅ **Shell configured**: Auto-sources ESP-IDF toolchain  
✅ **Device identified**: Connected to `/dev/ttyACM1`  
✅ **Example tested**: HA_on_off_light successfully flashed  
✅ **Home Assistant integration**: Device detected by Zigbee2MQTT  
✅ **LED control verified**: Toggle working via Home Assistant UI  
✅ **Project base created**: `remote/` directory ready for development
