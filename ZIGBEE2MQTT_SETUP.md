# Zigbee2MQTT Setup for ESP32-H2 Remote Control

## Device Overview

Your ESP32-H2 remote control has 4 endpoints:

- **Endpoint 10 (LED)**: Controllable light - receives on/off commands from Home Assistant
- **Endpoint 11-13 (Buttons)**: On/off switches - send toggle commands when pressed

## Why You Only See One Switch

In Zigbee2MQTT:
- **Controllable devices** (like the LED) show up as entities you can control
- **Button/Switch devices that SEND commands** need to be **bound** to work

## Current Status

✅ **Endpoint 10 (LED)** - Working! This is the "State" switch you see. It controls the LED.

❌ **Endpoints 11-13 (Buttons)** - Need binding to work. They're currently unbound (showing "None").

## How to Make Buttons Work

### Option 1: Bind Buttons to Control the LED (Simple Test)

This will make each button toggle the LED directly:

1. In Zigbee2MQTT, go to your device
2. Click the **"Bind"** tab
3. For **Endpoint 11** (Button 1):
   - Set Cluster: `genOnOff` (On/Off cluster)
   - Set Target: Your device (the remote itself)
   - Set Target Endpoint: `10` (the LED endpoint)
   - Click **Bind**
4. Repeat for **Endpoint 12** and **13**

Now when you press physical buttons, they'll toggle the LED!

### Option 2: Bind Buttons to Home Assistant (Advanced)

To make buttons trigger automations in Home Assistant, you need to bind them to a coordinator endpoint or use events.

**For Zigbee2MQTT**, buttons typically show up as **action events** rather than switch entities. You'll need to:

1. Check if button presses create events in Zigbee2MQTT logs
2. Use those events to trigger Home Assistant automations

## Naming Endpoints in Zigbee2MQTT

Zigbee2MQTT uses the endpoint descriptions from the device. To add custom names, you can:

1. Edit your device's configuration in Zigbee2MQTT
2. Add endpoint-specific friendly names in the Zigbee2MQTT configuration file

Or, we can modify the firmware to send better descriptive names in the Basic cluster.

## Expected Behavior After Binding

Once bound:
- Press **Button 1** (GPIO 4) → LED toggles
- Press **Button 2** (GPIO 5) → LED toggles  
- Press **Button 3** (GPIO 8) → LED toggles

The LED can also be controlled from Home Assistant's "State" switch.

## Alternative: Make Buttons Send Events Instead

If you want buttons to trigger Home Assistant automations (rather than directly controlling devices), we need to modify the firmware to:

1. Use a different cluster type (like IAS Zone or Scenes)
2. Or keep the current setup but configure Zigbee2MQTT to expose button presses as events

Let me know if you want to:
- A) Test the simple binding (buttons → LED)
- B) Modify firmware to work better with Home Assistant automations
- C) Add friendly names to endpoints
