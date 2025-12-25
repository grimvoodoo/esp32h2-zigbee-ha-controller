# Design Decisions

This document records key design decisions made during the project, including rationale and alternative options considered.

---

## 1. Power Management Strategy

**Date**: 2024-12-25  
**Status**: ✅ Decided  
**Decision**: Light Sleep with GPIO Wake Interrupts

### Chosen Approach: Light Sleep + GPIO Wake

**Implementation Details**:
- Use ESP32-H2 light sleep mode during idle periods
- Configure all 6 button GPIOs as wake sources
- GPIO interrupt triggers immediate wake from sleep
- Zigbee End Device (ZED) sleepy mode for network-level power management

**Rationale**:
- Meets the critical requirement of **zero-latency button response**
- No double-press needed (button works on first press)
- Wake-up time: ~1-10ms (acceptable for target < 100ms total latency)
- Good balance between power consumption and responsiveness
- Maintains Zigbee network association during sleep

**Expected Characteristics**:
- **Idle power**: ~50-200µA (needs measurement)
- **Wake latency**: 1-10ms
- **Battery life**: 6-12 months (depends on usage frequency)
- **User experience**: Immediate, no perceptible delay

**Implementation Steps**:
1. Configure GPIO pins with internal pull-ups for button detection
2. Enable GPIO wake sources for all button pins
3. Configure light sleep with automatic wake on any GPIO interrupt
4. Implement Zigbee message queue for immediate transmission on wake
5. Return to sleep after message acknowledgment

**References**:
- [ESP-IDF Light Sleep API](https://docs.espressif.com/projects/esp-idf/en/latest/esp32h2/api-reference/system/sleep_modes.html#light-sleep)
- [GPIO Wake Configuration](https://docs.espressif.com/projects/esp-idf/en/latest/esp32h2/api-reference/system/sleep_modes.html#gpio-wakeup)

---

### Alternative Option 1: Deep Sleep + ULP Co-processor (Not Chosen)

**Description**:
- ESP32-H2 enters deep sleep mode
- Ultra-Low Power (ULP) co-processor or GPIO wake on button press
- Full system wake-up and re-initialization required

**Pros**:
- **Minimal power consumption**: <10µA idle
- **Maximum battery life**: 1-2+ years possible
- **Best option for ultra-long battery life**

**Cons**:
- **Wake-up latency**: 50-200ms+ (unacceptable for instant response requirement)
- **Zigbee stack re-initialization**: May need to rejoin network
- **User experience**: Noticeable delay, may require double-press
- **Complex state management**: Need to save/restore Zigbee state

**When to Reconsider**:
- If battery life becomes more critical than response time
- If measured light sleep power consumption is too high (>500µA)
- If user acceptance testing shows 100-200ms delay is acceptable
- If future ESP-IDF versions improve deep sleep wake times

**Implementation Notes** (if reconsidered):
- Use `esp_deep_sleep_enable_gpio_wakeup()` for button wake
- Store critical Zigbee state in RTC memory
- Implement fast rejoin mechanism
- May need user education about slight delay

---

### Alternative Option 2: Always-On with Radio Power Management (Not Chosen)

**Description**:
- CPU stays active continuously
- Only radio/Zigbee layer enters low-power states
- Buttons detected via polling or interrupts

**Pros**:
- **Zero wake latency**: Instant button response
- **No state management**: System always ready
- **Simplest implementation**: No sleep/wake logic needed
- **Guaranteed instant response**: Best user experience

**Cons**:
- **High power consumption**: 2-10mA average (unacceptable for battery)
- **Short battery life**: Days to weeks, not months
- **Not practical for battery operation**: Would need frequent charging
- **Heat generation**: May require thermal management

**When to Reconsider**:
- If powered by wall adapter instead of battery
- If USB-powered version is acceptable
- If very large battery (e.g., 18650 Li-ion) is used
- For prototyping/testing before implementing sleep modes
- If measured light sleep wake time is unacceptable (>50ms)

**Implementation Notes** (if reconsidered):
- Use continuous FreeRTOS task for button monitoring
- Implement Zigbee radio duty cycling
- Add power supply filtering for cleaner operation
- Consider active cooling for enclosed designs

---

## Power Management Decision Matrix

| Approach | Idle Power | Wake Time | Battery Life | Response | Complexity | Chosen |
|----------|-----------|-----------|--------------|----------|-----------|--------|
| Light Sleep + GPIO Wake | ~100µA | 1-10ms | 6-12 months | Instant | Medium | ✅ Yes |
| Deep Sleep + ULP | <10µA | 50-200ms | 1-2+ years | Delayed | High | ❌ No |
| Always-On + Radio Mgmt | 2-10mA | 0ms | Days-Weeks | Instant | Low | ❌ No |

---

## Future Review Criteria

Revisit this decision if:

1. **Power consumption measurements** show light sleep exceeds 500µA average
2. **Wake latency measurements** exceed 20ms consistently
3. **Battery life testing** shows <3 months real-world usage
4. **User feedback** indicates response time issues
5. **New ESP-IDF features** improve deep sleep wake performance
6. **Hardware changes** (larger battery, external power, etc.)

---

## Testing Requirements

Before finalizing light sleep implementation:

- [ ] Measure actual light sleep current draw (target: <200µA)
- [ ] Measure wake-up latency from button press to code execution (target: <10ms)
- [ ] Measure Zigbee message send time after wake (target: <50ms)
- [ ] Test GPIO interrupt reliability across all 6 buttons
- [ ] Verify Zigbee network stays associated during sleep
- [ ] Calculate battery life based on measured values + usage patterns
- [ ] Test extended sleep periods (24hr+) for network stability

---

## Related Decisions

- **Button Debouncing**: TBD - Hardware vs Software
- **GPIO Configuration**: TBD - Internal vs External Pull-ups
- **Zigbee Device Type**: TBD - Remote Control vs Multi-Switch
- **Battery Type**: TBD - CR2032 vs AAA vs Li-ion
