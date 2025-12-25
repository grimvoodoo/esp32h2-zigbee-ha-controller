# Project Goals - ESP32-H2 Zigbee Remote Controller

## Project Overview

This project aims to create a battery-powered Zigbee remote controller for Home Assistant that provides instant, low-latency button control with minimal power consumption.

## Primary Objectives

### 1. Six-Button Remote Control
- Implement **6 independent buttons** that can be mapped to Home Assistant actions
- Each button should trigger configurable automations/actions in Home Assistant
- Buttons should be distinguishable in Home Assistant (separate events or entities)

### 2. Ultra-Low Power Operation
- **Minimize power consumption** when idle to maximize battery life
- Target: Months of operation on a single battery charge
- Use Zigbee End Device (sleepy device) mode for power savings
- Implement deep sleep or light sleep modes during idle periods

### 3. Zero-Latency User Experience
- **Instant response** when any button is pressed
- No perceptible delay between button press and action
- **Critical requirement**: Button press must work immediately - NOT require:
  - Wake-up period before the press registers
  - Double-press (one to wake, one to act)
  - User waiting for device to become ready

### 4. Home Assistant Integration
- Device appears in Home Assistant via Zigbee2MQTT
- Each button generates events or state changes that can trigger automations
- Reliable communication with the Zigbee coordinator

## Technical Requirements

### Hardware
- **MCU**: ESP32-H2 (802.15.4 radio for Zigbee)
- **Buttons**: 6 physical buttons (GPIO inputs with pull-up/down)
- **Power**: Battery-powered (CR2032, AAA, or similar)
- **Wake mechanism**: GPIO interrupt on button press

### Zigbee Configuration
- **Device Type**: Zigbee End Device (ZED) - sleepy device
- **Profile**: Zigbee Home Automation (HA)
- **Device Category**: Remote Control or Switch
- **Clusters**: 
  - On/Off cluster for basic button events
  - Scenes cluster (optional) for multi-button combinations
  - Power Configuration cluster for battery reporting

### Button Behavior
Each button should:
1. Wake the device from sleep via GPIO interrupt
2. Send Zigbee command immediately (no setup delay)
3. Wait briefly for acknowledgment
4. Return to sleep mode

### Power Management Strategy

**Key Challenge**: Balance between power consumption and responsiveness

**Approaches to investigate**:

1. **Light Sleep with GPIO Wake**
   - ESP32-H2 enters light sleep
   - GPIO interrupts configured to wake instantly
   - Radio stays partially active or can wake quickly
   - Pros: Fast wake-up, immediate button response
   - Cons: Higher power consumption than deep sleep

2. **Deep Sleep with Ultra-Low Power Co-processor**
   - Deep sleep for lowest power
   - ULP or GPIO wake on button press
   - Pros: Minimal power consumption
   - Cons: Wake-up latency may be unacceptable

3. **Zigbee Sleepy End Device Mode**
   - Use Zigbee's built-in power management
   - Device polls coordinator periodically or on-demand
   - Wake on button interrupt to send message
   - Pros: Standards-compliant, good power savings
   - Cons: Need to verify immediate response capability

**Preferred approach**: Light sleep with GPIO wake, leveraging Zigbee End Device polling with extended sleep intervals

## Use Cases

### Example Button Mappings
1. **Button 1**: Toggle living room lights
2. **Button 2**: Set "Movie Mode" scene
3. **Button 3**: Toggle bedroom lights
4. **Button 4**: Activate "Good Night" routine
5. **Button 5**: Toggle kitchen lights
6. **Button 6**: Panic/Emergency button

### User Experience Flow
```
[User presses Button 3]
    ↓ (0ms - GPIO interrupt fires)
[ESP32-H2 wakes from light sleep]
    ↓ (1-10ms - wake time)
[Zigbee message sent to coordinator]
    ↓ (20-50ms - network transmission)
[Home Assistant receives event]
    ↓ (minimal - automation triggers)
[Target lights toggle]
```

**Total target latency**: < 100ms from button press to Home Assistant action

## Success Criteria

### Functional Requirements
- ✅ All 6 buttons independently trigger Home Assistant events
- ✅ Button press works on first press (no wake-up press needed)
- ✅ Reliable communication with Zigbee2MQTT coordinator
- ✅ Battery status reporting to Home Assistant
- ✅ Device shows up correctly in Home Assistant UI

### Performance Requirements
- ✅ **Latency**: < 100ms from button press to Zigbee message sent
- ✅ **Battery life**: > 6 months on standard battery (target: 1+ year)
- ✅ **Reliability**: > 99% button press success rate
- ✅ **Wake time**: < 10ms from button interrupt to ready state

### Power Consumption Targets
- **Idle (sleep)**: < 10µA average
- **Wake + transmit**: < 50mA peak (brief duration)
- **Total average**: < 100µA (assuming infrequent button presses)

## Implementation Phases

### Phase 1: Basic Functionality ✓
- [x] Flash example Zigbee light code
- [x] Verify Zigbee2MQTT integration
- [x] Confirm Home Assistant connectivity

### Phase 2: Button Input (Current Phase)
- [ ] Configure 6 GPIO inputs for buttons
- [ ] Implement button debouncing
- [ ] Test button detection and interrupt handling
- [ ] Map buttons to different Zigbee commands

### Phase 3: Zigbee Remote Control Profile
- [ ] Change device type from "light" to "remote control"
- [ ] Implement proper remote control Zigbee clusters
- [ ] Configure button events (press, release, hold, etc.)
- [ ] Test Home Assistant event detection

### Phase 4: Power Optimization
- [ ] Implement light sleep mode
- [ ] Configure GPIO wake on any button press
- [ ] Measure wake-up latency
- [ ] Verify immediate button response
- [ ] Optimize sleep/wake cycle

### Phase 5: Advanced Features
- [ ] Battery voltage monitoring and reporting
- [ ] LED feedback (optional, power-dependent)
- [ ] Long-press detection for alternate actions
- [ ] Multi-button combinations (optional)
- [ ] OTA (Over-The-Air) firmware updates

### Phase 6: Production Refinement
- [ ] PCB design (if moving beyond dev board)
- [ ] Enclosure design
- [ ] Battery management optimization
- [ ] Final power consumption measurements
- [ ] Reliability and stress testing

## Key Design Decisions to Make

### 1. Button Event Type
**Options**:
- **Toggle commands**: Each button sends on/off toggle to a virtual light entity
- **Scene activation**: Buttons trigger Zigbee scenes
- **Custom cluster**: Send custom commands/attributes
- **IAS Zone**: Use security/button cluster

**Recommendation**: Use Zigbee HA remote control profile with scene or on/off clusters

### 2. Wake Strategy
**Options**:
- **GPIO interrupt + light sleep**: Fast wake, moderate power
- **RTC timer + deep sleep**: Low power, slower wake
- **Always-on with radio sleep**: Fastest, highest power

**Recommendation**: GPIO interrupt + light sleep (test and measure first)

### 3. Button Feedback
**Options**:
- **LED indication**: Visual feedback (costs power)
- **No feedback**: Rely on Home Assistant action as confirmation
- **Haptic (future)**: Vibration motor feedback

**Recommendation**: Start without LED, add if power budget allows

## Open Questions

1. **What is the actual wake latency from light sleep on ESP32-H2?**
   - Need to measure and verify it meets < 10ms requirement

2. **Can Zigbee messages be sent immediately after wake?**
   - Does Zigbee stack need re-initialization time?
   - Can we pre-configure messages to minimize processing?

3. **What is the realistic battery life with light sleep?**
   - Need to measure actual power consumption in both states
   - Calculate based on button press frequency (e.g., 50 presses/day)

4. **Does Zigbee2MQTT support remote control device type?**
   - Verify compatibility and event format
   - May need specific Zigbee clusters for proper recognition

5. **GPIO configuration for buttons**
   - Pull-up or pull-down resistors?
   - Internal or external resistors?
   - Debouncing in hardware or software?

## Resources and References

- **ESP32-H2 Low Power Modes**: [ESP-IDF Sleep Modes Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32h2/api-reference/system/sleep_modes.html)
- **Zigbee Remote Control Profile**: Zigbee HA specification section 7.6
- **Zigbee2MQTT Device Support**: [Zigbee2MQTT Supported Devices](https://www.zigbee2mqtt.io/supported-devices/)
- **ESP Zigbee SDK Power Examples**: Check ESP-IDF examples for sleepy end device implementations

## Constraints and Limitations

- ESP32-H2 has limited GPIOs (verify pin count for 6 buttons + power)
- Zigbee network capacity (number of devices on coordinator)
- Battery size vs device size trade-offs
- Cost constraints (dev board vs custom PCB)
- Range limitations (Zigbee signal through walls/distance)

## Success Metrics

After completion, measure and document:
- Average idle power consumption (µA)
- Button press to action latency (ms)
- Battery life in real-world usage (days/months)
- Button press reliability (%)
- Zigbee network reliability (% successful transmissions)
- Wake-up time from sleep (ms)
