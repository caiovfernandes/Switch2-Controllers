# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

NS2 Bluetooth Gamepad is a Python tool for connecting Nintendo Switch-compatible controllers (Pro Controller, Joy-Con, GameCube Controller) via Bluetooth and mapping them to virtual Xbox 360 gamepads on Windows. The project uses the bleak library for Bluetooth Low Energy communication and vgamepad with ViGEmBus for virtual gamepad emulation.

**Platform:** Windows only (requires ViGEmBus driver for virtual gamepad support)

## Key Files and Versions

- **NS2-Connect.py** (v1.8.2) - Latest version with full GUI, button remapping, and trigger configuration
- **ns2_gui.py** (v1.7) - GUI version without remapping features
- **ns2-ble-cgamepad.py** (v1.6) - Command-line version focused on gamepad mapping
- **ns2-bleak-0.22.2-vgamepad.py** - Stable version using bleak 0.22.2 (current versions may have compatibility issues)
- **ns2-ble-monitor.py** (v1.4) - Monitoring-only version with interactive debugging
- **gc_enabler_daemon.c** - C daemon for USB GameCube controller enablement (uses libusb)
- **nso_gc2_monitor.c** - C-based HID monitor for NSO GameCube controllers (uses hidapi)

**Note:** Per README, the current ns2-ble-cgamepad.py may not work correctly; use ns2-bleak-0.22.2-vgamepad.py if issues occur.

## Running the Application

### Python Scripts

```bash
# Run latest version with full features
python3 NS2-Connect.py

# Run with command-line options (older versions)
python3 ns2-ble-cgamepad.py --debug
python3 ns2-ble-cgamepad.py --verbose
```

### Pre-compiled Executables

```bash
# Windows executables (no Python required)
NS2-Connect.exe
ns2_gui.exe
```

### C Programs

```bash
# Compile USB GameCube enabler daemon
gcc gc_enabler_daemon.c -o gc_enabler_daemon -lusb-1.0

# Compile NSO GameCube HID monitor
gcc nso_gc2_monitor.c -o nso_gc2_monitor -lhidapi
```

## Dependencies

### Python Dependencies
- Python 3.7+ (tested with 3.12)
- bleak 0.22.2 (newer versions may have compatibility issues)
- vgamepad 0.1.0
- tkinter (for GUI versions)

### System Dependencies
- ViGEmBus driver (https://vigembusdriver.com)
- For C programs: libusb-1.0, hidapi

### Installation
```bash
pip install bleak==0.22.2 vgamepad==0.1.0
```

## Architecture

### Controller Communication Flow

1. **BLE Scanning** - Uses bleak.BleakScanner to discover Nintendo devices by manufacturer data (vendor ID 0x057E)
2. **Connection** - Establishes BLE connection and identifies controller type via product ID
3. **Initialization State Machine** - ControllerState enum manages setup sequence:
   - READ_INFO → READ_LTK → SET_BDADDR → READ_NEW_LTK → SET_LED → EN_REPORT → DONE
4. **Notification Callbacks** - Receives input reports via BLE characteristics (NINTENDO_INPUT_UUID)
5. **Input Processing** - Parses button states, analog sticks, and triggers from raw data
6. **Virtual Gamepad Mapping** - Maps Nintendo inputs to Xbox 360 controller via vgamepad

### Key Components

**Controller Type Detection:**
- Product IDs: 0x2009 (Pro), 0x2006 (Joy-Con L), 0x2007 (Joy-Con R), 0x2073 (GameCube)
- Manufacturer data parsing handles different protocol versions

**Button Mapping System:**
- SW2 IntEnum defines Nintendo button bit positions (Y=0, X=1, B=2, A=3, etc.)
- GC_BUTTON_MAP and SWITCH_BUTTON_MAP map SW2 values to string names
- XBOX_BUTTON_MAP translates string names to vg.XUSB_BUTTON values
- Dynamic remapping for GL/GR buttons (Pro/Joy-Con only) via GUI

**Analog Input Processing:**
- SPI memory read (address 0x603D0, length 0x18) retrieves factory calibration
- normalize_axis() applies calibration data with deadzone and range mapping
- 12-bit raw values (10-bit stick data encoded in 3 bytes per axis)
- Converted to Xbox range (-32768 to 32767)

**GameCube Trigger Handling:**
- Analog trigger data extracted from bytes 60-61 (or 12-13 in some reports)
- Configurable deadzone (default 35) and threshold (default 209)
- Digital fallback if analog data unavailable
- GUI sliders for runtime configuration (NS2-Connect.py)

**Rumble System:**
- vgamepad notification callback receives rumble commands from virtual gamepad
- Converts Xbox rumble (left motor, right motor) to Nintendo rumble packets
- Rumble data sent via BLE output characteristic

### GUI Architecture (NS2-Connect.py, ns2_gui.py)

- Main thread runs tkinter event loop
- Background thread runs asyncio event loop for BLE operations
- Queue-based communication:
  - `gui_output_queue` - Log messages to GUI console
  - `status_update_queue` - Live controller state updates
  - `layout_update_queue` - Dynamic UI changes based on controller type
- Dynamic layout switches between GameCube and Pro/Joy-Con configurations

### Threading Model

- GUI runs in main thread
- Bluetooth operations run in separate thread with dedicated asyncio event loop
- Thread-safe communication via queue.Queue
- Signal handlers for graceful shutdown (Ctrl+C)

## Important Technical Details

### BLE UUIDs
- HID Service: `00001812-0000-1000-8000-00805f9b34fb`
- Nintendo Service: `ab7de9be-89fe-49ad-828f-118f09df7fd0`
- Nintendo Input Characteristic: `ab7de9be-89fe-49ad-828f-118f09df7fd2`

### Controller Pairing
- Pro Controller: Hold small pairing button on top
- Joy-Con: Hold pairing button on side
- GameCube Controller: Hold pairing button on adapter
- Ensure controller not connected to other devices before pairing

### Known Issues
- Joy-Cons only supported as individual controllers, not combined mode
- Some interactive features may not work correctly (per README)
- Current ns2-ble-cgamepad.py version has known bugs - use ns2-bleak-0.22.2-vgamepad.py
- bleak 1.0+ may have compatibility issues - recommend bleak 0.22.2

### Button Constants
- GL (Grip Left) and GR (Grip Right) are special buttons (bits 24-25 in SW2 enum)
- GameCube C button mapped to bit 14
- LED patterns defined in BT_HID_LED_DEV_ID_MAP for player indicators

### Data Parsing
- Input reports start with report ID byte
- Button state in bytes 4-7 (32-bit little-endian)
- Stick data in bytes 10-15 (3 bytes per stick, 12-bit values)
- GameCube triggers in bytes 60-61 or 12-13 depending on report format

## Development Notes

### Adding New Features

When modifying button mappings or controller behavior:
1. Update SW2 IntEnum if adding new button constants
2. Update GC_BUTTON_MAP or SWITCH_BUTTON_MAP for name mappings
3. Update XBOX_BUTTON_MAP if mapping to new Xbox buttons
4. Test with actual hardware - emulators may behave differently

### Calibration System

Calibration data structure (parsed from SPI memory):
```python
{
    "LX": {"min": int, "center": int, "max": int, "deadzone": 300},
    "LY": {"min": int, "center": int, "max": int, "deadzone": 300},
    "RX": {"min": int, "center": int, "max": int, "deadzone": 300},
    "RY": {"min": int, "center": int, "max": int, "deadzone": 300}
}
```

Default ranges: center ± 900, deadzone 300

### Cross-platform Considerations

Current codebase is Windows-only due to ViGEmBus dependency. For cross-platform support, would need alternative virtual gamepad solutions (e.g., evdev on Linux, IOKit on macOS).

## License

MIT License. Portions derived from sources under Apache-2.0 (Copyright 2025, Jacques Gagnon).

**Disclaimer:** Not affiliated with or endorsed by Nintendo.
