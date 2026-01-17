# Switch 2 Pro Controller Adaptation Guide

## Overview

This document explains how to adapt the NS2 Driver to support the Nintendo Switch 2 Pro Controller when it is released. Since the Switch 2 controller protocol is currently unknown, this driver is based on the current Switch Pro Controller.

**Last Updated**: January 2026
**Status**: Switch 2 not yet released - protocol unknown

## Prerequisites for Adaptation

Before adapting this driver for Switch 2, you will need:

1. **Switch 2 Pro Controller** - physical hardware for testing
2. **Protocol Documentation** - either:
   - Official Nintendo documentation (unlikely to be public)
   - Community reverse engineering (check forums, GitHub)
   - Bluetooth packet captures from the actual controller
3. **Development Environment** - WDK, Visual Studio, etc. (see main README.md)

## Likely Changes Needed

Based on typical hardware revisions, expect these potential changes:

### 1. **Hardware Identification** (HIGH PRIORITY)

#### File: `NS2Driver/inc/Driver.h`

```cpp
// CURRENT (Switch 1):
#define NINTENDO_PRODUCT_ID_PRO         0x2009

// ADD (Switch 2 - UPDATE WHEN KNOWN):
#define NINTENDO_PRODUCT_ID_SWITCH2_PRO 0x????  // Replace ???? with actual PID
```

**How to find the Product ID:**
1. Connect Switch 2 controller to Windows
2. Open Device Manager → Bluetooth → Properties
3. Details tab → Hardware IDs
4. Look for `USB\VID_057E&PID_XXXX` or `BTHLE\VID_057E&PID_XXXX`
5. XXXX is your Product ID

#### File: `NS2Driver/inf/NS2Driver.inf`

```inf
[Standard.NT$ARCH$]
; ADD THIS LINE (update XXXX with actual PID):
%NS2Driver.DeviceDesc%=NS2Driver_Device, USB\VID_057E&PID_XXXX
```

#### File: `NS2Driver/src/Device.cpp` - Add detection case:

```cpp
case NINTENDO_PRODUCT_ID_SWITCH2_PRO:
    DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: Switch 2 Pro Controller");
    deviceContext->IsGameCubeController = FALSE;
    deviceContext->ProtocolVersion = 2;  // Mark as version 2
    break;
```

---

### 2. **Input Report Format** (CRITICAL)

#### File: `NS2Driver/src/Protocol.cpp` - Function: `NS2ParseInputReport()`

This is the **MOST CRITICAL** function to update. The input report format may change.

**Current Switch 1 format:**
```
Byte 0:     Report ID (usually 0x30 or 0x21)
Bytes 1-3:  Timer/Reserved
Bytes 4-7:  Buttons (32-bit little-endian)
Bytes 8-9:  Reserved
Bytes 10-15: Left stick (bytes 10-12) + Right stick (bytes 13-15)
             12-bit values encoded: [LSB, MSB_nibble]
Bytes 16+:  Extra data (varies)
```

**What might change in Switch 2:**
- Report ID might be different
- Button bytes might be at different offsets
- New buttons might be added (e.g., touchpad button, screenshot button)
- Stick encoding might use 16-bit instead of 12-bit
- Additional sensors (gyro always-on, better accelerometer)

**How to adapt:**

1. **Capture a report** from Switch 2 controller:
   ```cpp
   // Add debug output in NS2EvtUsbInterruptPipeReadComplete():
   DbgPrint(DBGPRINT_LEVEL_INFO, "Raw report (%d bytes): %02X %02X %02X %02X...",
            NumBytesTransferred, inputBuffer[0], inputBuffer[1], ...);
   ```

2. **Press buttons while watching debug output** to identify bit positions

3. **Update parsing code**:
   ```cpp
   NTSTATUS NS2ParseInputReport(...)
   {
       // Detect protocol version
       if (DeviceContext->ProtocolVersion == 2) {
           // SWITCH 2 PARSING
           return NS2ParseInputReport_Switch2(DeviceContext, InputBuffer, ...);
       } else {
           // SWITCH 1 PARSING (current code)
           buttonState = *(PULONG)&InputBuffer[4];
           // ... existing code ...
       }
   }
   ```

4. **Create separate parsing function** for clarity:
   ```cpp
   NTSTATUS NS2ParseInputReport_Switch2(
       _In_ PDEVICE_CONTEXT DeviceContext,
       _In_ PUCHAR InputBuffer,
       _In_ SIZE_T InputBufferLength,
       _Out_ PUCHAR XboxReport,
       _Out_ SIZE_T* XboxReportLength)
   {
       // Implement Switch 2-specific parsing here
       // Example: if button bytes moved to offset 6:
       buttonState = *(PULONG)&InputBuffer[6];  // Instead of 4

       // Check for new buttons
       BOOLEAN touchpadButton = (buttonState & SWITCH2_TOUCHPAD_BIT) != 0;

       // ... rest of parsing ...
   }
   ```

---

### 3. **Button Mappings** (MEDIUM PRIORITY)

#### File: `NS2Driver/src/Protocol.cpp`

If Switch 2 adds new buttons or changes bit positions:

**Current button bits (SW2 enum):**
```cpp
#define SW2_Y       0
#define SW2_X       1
#define SW2_B       2
#define SW2_A       3
// ... etc
```

**Possible Switch 2 additions:**
```cpp
// ADD THESE if Switch 2 has new buttons:
#define SW2_TOUCHPAD    26  // Hypothetical touchpad button
#define SW2_SCREENSHOT2 27  // Enhanced screenshot
#define SW2_SHARE       28  // Share button
```

**Map new buttons to Xbox equivalents:**
```cpp
// In button mapping section:
if (buttonState & (1 << SW2_TOUCHPAD)) {
    // Maybe map to Xbox Back button or ignore
    xboxButtons |= XBOX_BUTTON_BACK;
}
```

---

### 4. **Analog Sticks** (MEDIUM PRIORITY)

#### Current encoding: 12-bit (0-4095) in 3 bytes

```cpp
// Current Switch 1:
rawLX = InputBuffer[10] | ((InputBuffer[11] & 0xF) << 8);  // 12-bit
rawLY = (InputBuffer[11] >> 4) | (InputBuffer[12] << 4);   // 12-bit
```

**If Switch 2 uses 16-bit encoding:**
```cpp
// Hypothetical Switch 2:
rawLX = *(PUSHORT)&InputBuffer[10];  // 16-bit little-endian
rawLY = *(PUSHORT)&InputBuffer[12];  // 16-bit little-endian
rawRX = *(PUSHORT)&InputBuffer[14];
rawRY = *(PUSHORT)&InputBuffer[16];
```

**Check:** Press sticks to extremes and verify values reach full range (0-4095 for 12-bit, 0-65535 for 16-bit).

---

### 5. **Calibration Data** (MEDIUM PRIORITY)

#### File: `NS2Driver/src/Protocol.cpp` - Function: `NS2ReadCalibrationData()`

**Current Switch 1:** Calibration stored at SPI address `0x603D0`, length `0x18` bytes

**What might change:**
- Different SPI address
- Different data format
- Additional calibration parameters (e.g., for new sensors)

**How to adapt:**
1. Send SPI read to known address, check if data is valid
2. If invalid, try scanning nearby addresses (0x603D0, 0x6000, 0x8000, etc.)
3. Compare calibration structure:
   ```cpp
   // Current: min, center, max for each axis (6 bytes per axis)
   // Switch 2 might add: linearity correction, temperature compensation, etc.
   ```

**Testing calibration:**
- If sticks don't center at 0 or don't reach full range, calibration is wrong
- Use Windows' `joy.cpl` to verify stick ranges

---

### 6. **Triggers** (LOW PRIORITY)

**Current:**
- Pro Controller / Joy-Con: Digital only (ZL/ZR buttons)
- GameCube: Analog (bytes 60-61 or 12-13)

**If Switch 2 adds analog triggers:**

```cpp
// In NS2ParseInputReport():
if (DeviceContext->ProductId == NINTENDO_PRODUCT_ID_SWITCH2_PRO) {
    // Check for analog trigger data
    if (InputBufferLength >= 18) {  // Hypothetical location
        leftTrigger = InputBuffer[16];   // 0-255
        rightTrigger = InputBuffer[17];  // 0-255
    }
}
```

---

### 7. **Rumble** (LOW PRIORITY)

#### File: `NS2Driver/src/Protocol.cpp` - Function: `NS2SendRumbleCommand()`

**Current Switch 1:** Uses proprietary HD Rumble format (complex frequency + amplitude encoding)

**What might change:**
- Different rumble frequencies
- More motors (e.g., separate trigger rumble like Xbox Elite)
- Different packet format

**Implementation stub (currently not implemented):**
```cpp
NTSTATUS NS2SendRumbleCommand(...)
{
    if (DeviceContext->ProtocolVersion == 2) {
        // SWITCH 2 RUMBLE FORMAT
        // Build Switch 2-specific rumble packet
    } else {
        // SWITCH 1 RUMBLE FORMAT
        // Current HD Rumble encoding
    }
}
```

---

### 8. **New Features** (OPTIONAL)

If Switch 2 adds new features, consider exposing them:

#### Touchpad (if added)
- Could expose as separate HID device (like PS4/PS5 controllers)
- Or map to mouse input
- Or add to HID descriptor as digitizer

#### Always-On Gyro
- Expose via HID sensor collection
- Useful for motion controls in games

#### NFC Improvements
- Likely still separate from main HID interface
- May not need driver changes

---

## Step-by-Step Adaptation Process

### Phase 1: Detection (Day 1)
1. Get actual Switch 2 controller hardware
2. Connect to Windows, find Product ID
3. Update `Driver.h`, `Device.cpp`, and `.inf` file with new PID
4. Rebuild and install driver
5. Verify driver loads (check Device Manager)

### Phase 2: Basic Input (Days 2-3)
1. Add debug logging to `NS2EvtUsbInterruptPipeReadComplete()`
2. Capture raw input reports
3. Press each button and watch debug output to find bit positions
4. Update button parsing in `NS2ParseInputReport()`
5. Test in `joy.cpl` - verify all buttons work

### Phase 3: Analog Sticks (Days 4-5)
1. Identify stick data location in input report
2. Determine encoding (12-bit vs 16-bit)
3. Update stick parsing code
4. Test stick ranges and centering
5. Fix calibration if needed

### Phase 4: Triggers (Day 6)
1. If analog: find trigger data bytes
2. Update trigger parsing
3. Test with games that use analog triggers

### Phase 5: Rumble (Days 7-8)
1. Research Switch 2 rumble format (community docs)
2. Implement rumble packet conversion
3. Test with games/apps that send rumble

### Phase 6: Polish (Days 9-10)
1. Remove debug logging
2. Test all features thoroughly
3. Update documentation
4. Submit for code signing

---

## Testing Checklist

Once adapted, test these scenarios:

- [ ] Driver loads automatically when controller connected
- [ ] All buttons register correctly in `joy.cpl`
- [ ] Analog sticks reach full range (-32768 to 32767)
- [ ] Sticks center at 0 when released
- [ ] D-pad works (all 4 directions + diagonals)
- [ ] Triggers work (analog if supported)
- [ ] Rumble works (if implemented)
- [ ] Controller works in actual games (test 3+ titles)
- [ ] Multiple controllers work simultaneously
- [ ] Controller reconnects after sleep/wake
- [ ] Controller survives Bluetooth disconnect/reconnect

---

## Common Pitfalls

### Pitfall 1: Assuming Same Protocol
**Don't assume** Switch 2 uses the exact same protocol as Switch 1. Even minor hardware revisions can change report formats.

### Pitfall 2: Hardcoded Offsets
```cpp
// BAD:
buttonState = *(PULONG)&InputBuffer[4];  // Hardcoded offset

// GOOD:
ULONG buttonOffset = (DeviceContext->ProtocolVersion == 2) ? 6 : 4;
buttonState = *(PULONG)&InputBuffer[buttonOffset];
```

### Pitfall 3: Ignoring Report ID
Different report IDs may have different formats. Always check `InputBuffer[0]`.

### Pitfall 4: Not Testing Edge Cases
Test:
- Multiple buttons pressed simultaneously
- Stick at exact center
- Stick at exact maximum
- Rapid button presses
- Extended use (>30 minutes)

---

## Resources

### When Switch 2 is Released, Check:

1. **dekuNukem's Nintendo Switch Reverse Engineering**
   - GitHub: https://github.com/dekuNukem/Nintendo_Switch_Reverse_Engineering
   - Most comprehensive Switch 1 protocol docs
   - Likely to be updated for Switch 2

2. **CTCaer's Joycon Toolkit**
   - May have Switch 2 support added

3. **Reddit**: r/SwitchHacks, r/emulation
   - Community will reverse engineer quickly

4. **Controller Packet Capture Tools**
   - Wireshark with Bluetooth plugin
   - nRF Sniffer for Bluetooth LE
   - USBPcap for USB mode

### Packet Capture Instructions

To capture raw Bluetooth data from Switch 2:

1. Install Wireshark
2. Install nRF Sniffer or use Windows built-in Bluetooth capture
3. Start capture
4. Connect Switch 2 controller
5. Press buttons, move sticks, trigger rumble
6. Stop capture
7. Filter for Nintendo Switch 2 traffic
8. Analyze HID report structure

---

## Getting Help

If you're adapting this driver for Switch 2 and get stuck:

1. **Check community resources** (dekuNukem, etc.)
2. **Capture and compare** reports side-by-side with Switch 1
3. **Ask in forums**: r/SwitchHacks, GBAtemp, Nintendo Homebrew Discord
4. **Open an issue** in this repository with:
   - Raw packet captures
   - What you've tried
   - Specific errors or unexpected behavior

---

## Contributing Your Adaptation

Once you've successfully adapted the driver for Switch 2:

1. Fork this repository
2. Create a branch: `switch2-support`
3. Add your changes with clear comments
4. Update this guide with actual findings
5. Submit a pull request
6. Include:
   - Switch 2 Product ID
   - Report format documentation
   - Test results
   - Any protocol differences found

---

## Current Status

**As of January 2026:**
- ❌ Switch 2 not released
- ❌ Protocol unknown
- ✅ Driver framework ready for adaptation
- ✅ Clear adaptation points marked in code
- ✅ This guide completed

**When Switch 2 is released**, update this section with actual findings.

---

## Contact

For questions about Switch 2 adaptation:
- Open an issue in the main repository
- Tag with `switch2-support` label

---

*This guide will be updated as soon as Switch 2 controller information becomes available.*
