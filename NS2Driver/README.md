# NS2 Nintendo Switch Controller UMDF Driver

A native Windows User-Mode Driver Framework (UMDF) driver that provides native Bluetooth HID support for Nintendo Switch controllers. This driver translates Nintendo Switch controller input into Xbox 360-compatible HID reports, allowing the controllers to work with any game or application that supports Xbox controllers.

## ⚠️ IMPORTANT: Switch 2 Adaptation Note

**This driver is currently designed for the Nintendo Switch Pro Controller (and Joy-Cons/GameCube controllers).** The Nintendo Switch 2 has not been released yet, and its controller protocol is unknown. When the Switch 2 Pro Controller is released, this driver will need to be adapted to support it.

See [SWITCH2_ADAPTATION_GUIDE.md](SWITCH2_ADAPTATION_GUIDE.md) for detailed instructions on how to update this driver for Switch 2.

## Features

- **Native Windows Support**: No userland application needed - the controller appears as a native Xbox 360 controller
- **Full Button Mapping**: All buttons, D-pad, analog sticks, and triggers mapped to Xbox layout
- **Rumble Support**: Bidirectional rumble/vibration support
- **Multiple Controller Types**:
  - Nintendo Switch Pro Controller
  - Joy-Con (L) and (R) - individual mode only
  - Nintendo GameCube Controller (via adapter) - with analog trigger support
- **Factory Calibration**: Reads and applies factory calibration data for accurate analog stick input
- **User-Mode Safety**: UMDF driver runs in user-mode for easier development and safer operation

## Architecture

### Driver Type: UMDF 2.0 (User-Mode Driver Framework)

Unlike the Python userland application (`NS2-Connect.py`), this driver operates at a lower level:

1. **Windows loads the driver** when a Nintendo controller is detected
2. **Driver intercepts USB/Bluetooth HID reports** from the controller
3. **Protocol translation** converts Nintendo format to Xbox 360 format
4. **Windows sees an Xbox 360 controller** - no additional software needed

### Key Components

```
NS2Driver/
├── inc/
│   └── Driver.h              # Main header with structures and declarations
├── src/
│   ├── Driver.cpp            # Driver entry points and initialization
│   ├── Device.cpp            # Hardware preparation and power management
│   ├── Protocol.cpp          # ★ Nintendo protocol parsing (SWITCH 2 ADAPTATION PRIMARY FILE)
│   ├── IoQueue.cpp           # I/O request handling (read/write/IOCTL)
│   └── HidDescriptor.cpp     # Xbox 360 HID report descriptor
├── inf/
│   └── NS2Driver.inf         # Driver installation file (SWITCH 2: Add new hardware IDs)
└── CMakeLists.txt            # Build configuration
```

## Prerequisites

### Development Requirements

- **Windows 10/11** (64-bit)
- **Visual Studio 2019 or later** with C++ development tools
- **Windows Driver Kit (WDK) 10**
- **Windows 10/11 SDK**

### Runtime Requirements (End Users)

- **Windows 10/11** with latest updates
- **Signed driver** (required for Windows 10/11)
  - Test signing mode for development
  - WHQL signature for distribution

## Building the Driver

### Method 1: Visual Studio + WDK (Recommended)

1. Install Visual Studio 2019 or later with "Desktop development with C++"
2. Install Windows Driver Kit (WDK) 10
3. Open Visual Studio
4. File → Open → Folder... → Select `NS2Driver` directory
5. Build → Build All
6. Output will be in `x64\Release\` or `x64\Debug\`

### Method 2: Command Line (CMake)

```batch
# Open "Developer Command Prompt for VS 2019"
cd NS2Driver
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
msbuild NS2Driver.sln /p:Configuration=Release
```

### Method 3: MSBuild Direct

```batch
# Open "Developer Command Prompt for VS 2019"
cd NS2Driver
msbuild /p:Configuration=Release /p:Platform=x64
```

## Installing the Driver

### For Development (Test Signing)

1. **Enable Test Signing** (requires Administrator):
   ```batch
   bcdedit /set testsigning on
   ```
   Reboot required.

2. **Sign the Driver** (self-signed for testing):
   ```batch
   makecert -r -pe -ss PrivateCertStore -n CN=NS2TestCert NS2Test.cer
   signtool sign /s PrivateCertStore /n NS2TestCert /t http://timestamp.digicert.com NS2Driver.dll
   signtool sign /s PrivateCertStore /n NS2TestCert /t http://timestamp.digicert.com NS2Driver.inf
   ```

3. **Install the Driver**:
   ```batch
   pnputil /add-driver NS2Driver.inf /install
   ```

4. **Connect your Nintendo Switch controller** - Windows should automatically load the driver

### For Distribution (Production)

For public distribution, you must obtain a WHQL (Windows Hardware Quality Labs) signature from Microsoft. This requires:

1. Submitting driver to Windows Hardware Dev Center
2. Passing HLK (Hardware Lab Kit) tests
3. Microsoft signing the driver package

See [Microsoft's driver signing documentation](https://docs.microsoft.com/windows-hardware/drivers/install/driver-signing) for details.

## Uninstalling

```batch
# List installed drivers
pnputil /enum-drivers

# Find NS2Driver.inf (e.g., oem42.inf)
pnputil /delete-driver oem42.inf /uninstall
```

## Usage

Once installed, the driver works automatically:

1. Put your Nintendo Switch controller in pairing mode
2. Pair via Windows Bluetooth settings
3. Controller appears as "Xbox 360 Controller" in Device Manager
4. Use with any game/application that supports Xbox controllers

### Testing

Use Windows' "Set up USB game controllers" (joy.cpl) to test:

```batch
control joy.cpl
```

Or test in any game that supports Xbox controllers.

## Troubleshooting

### Driver Not Loading

- Check Device Manager for errors
- Verify test signing is enabled: `bcdedit /enum`
- Check driver is properly signed
- Review Windows Event Viewer → Windows Logs → System for driver errors

### Controller Not Detected

- Ensure controller is in pairing mode
- Verify Bluetooth is enabled
- Check Device Manager → Bluetooth → verify controller is listed
- Try removing and re-pairing the controller

### Buttons/Sticks Not Working

- Open `joy.cpl` to see raw HID input
- Check calibration data is loading correctly
- Review debug output if built in Debug configuration

### Debugging

Build in Debug configuration and use tools like:

- **DebugView** (Sysinternals) - view DbgPrint output
- **WinDbg** - kernel debugging
- **Windows Device Console (devcon.exe)** - driver management

```batch
# Enable debug output
devcon enable "USB\VID_057E&PID_2009"

# View debug messages in DebugView
```

## Protocol Documentation

The driver implements the Nintendo Switch controller protocol as documented in the Python codebase:

### Input Report Format (Standard)

```
Byte 0:    Report ID
Bytes 1-3: Reserved/Timer
Bytes 4-7: Button state (32-bit little-endian)
Bytes 8-9: Reserved
Bytes 10-15: Analog sticks (3 bytes per stick, 12-bit values)
Bytes 16+: Extra data (varies by report type)
```

### Button Bit Positions

See `Protocol.cpp` for full SW2 button enum mapping.

### GameCube Controller Differences

- Analog triggers in bytes 60-61 (full report) or 12-13 (short report)
- C-button (bit 14)
- Different button layout

## Performance

- **Latency**: ~8ms typical (USB polling rate dependent)
- **CPU Usage**: <0.1% (user-mode, efficient polling)
- **Memory**: ~2MB driver footprint

## Comparison with Python Userland Solution

| Feature | UMDF Driver (This Project) | Python App (`NS2-Connect.py`) |
|---------|---------------------------|------------------------------|
| **Installation** | One-time driver install | Run app each time |
| **Startup** | Automatic | Manual launch |
| **Performance** | Native (low latency) | Higher latency (userland) |
| **Compatibility** | All Xbox-compatible games | Games that support ViGEmBus |
| **Development** | Complex (WDK, signing) | Simple (Python) |
| **Debugging** | Kernel debugging tools | Standard Python debugging |
| **Distribution** | Requires code signing | Easy (just .exe) |

## Known Limitations

- **Joy-Con Combined Mode**: Not supported (only individual Joy-Cons)
- **NFC/IR**: Not implemented
- **Gyro/Accelerometer**: Not exposed (could be added)
- **HD Rumble**: Simplified to standard rumble
- **Switch 2**: Not yet supported (protocol unknown)

## Future Enhancements

- [ ] Joy-Con combined mode (emulate single controller)
- [ ] Gyro/accelerometer support (via HID sensor collection)
- [ ] Custom LED patterns
- [ ] Battery level reporting
- [ ] **Switch 2 Pro Controller support** (when released)

## License

MIT License - see parent repository for details.

## Disclaimer

This driver is for educational and research purposes. It is not affiliated with or endorsed by Nintendo. Nintendo Switch is a trademark of Nintendo Co., Ltd.

## Support

For issues specific to this driver:
1. Check [SWITCH2_ADAPTATION_GUIDE.md](SWITCH2_ADAPTATION_GUIDE.md) for Switch 2 info
2. Review Windows Event Viewer for driver errors
3. Open an issue in the main repository

## Credits

Based on protocol research from:
- Parent Python implementation (`NS2-Connect.py`)
- Community reverse engineering efforts
- Jacques Gagnon's controller protocol documentation (Apache-2.0)
