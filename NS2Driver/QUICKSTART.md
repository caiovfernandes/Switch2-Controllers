# Quick Start Guide

Get the NS2 Driver up and running in 15 minutes.

## For Users (Just Want to Use It)

### Prerequisites
- Windows 10/11 (64-bit)
- Nintendo Switch Pro Controller, Joy-Con, or GameCube Controller
- Bluetooth adapter

### Installation

1. **Download the latest release**
   - Get `NS2Driver-vX.X.X.zip` from the Releases page
   - Extract to a folder (e.g., `C:\NS2Driver`)

2. **Enable Test Signing** (Administrator required)
   ```batch
   bcdedit /set testsigning on
   ```
   **Reboot your computer**

3. **Install the driver**
   ```batch
   cd C:\NS2Driver
   pnputil /add-driver NS2Driver.inf /install
   ```

4. **Pair your controller**
   - Put controller in pairing mode (hold pairing button)
   - Windows Settings → Bluetooth & devices → Add device
   - Select your Nintendo controller
   - Windows will automatically load the NS2 driver

5. **Test**
   ```batch
   control joy.cpl
   ```
   Your controller should appear as "Xbox 360 Controller"

### Uninstall

```batch
# Find the driver
pnputil /enum-drivers | findstr NS2

# Delete it (replace oemXX.inf with actual name)
pnputil /delete-driver oemXX.inf /uninstall

# Disable test signing (optional)
bcdedit /set testsigning off
# Reboot
```

---

## For Developers (Building from Source)

### Prerequisites
- Windows 10/11 (64-bit)
- Visual Studio 2019 or later with C++ tools
- Windows Driver Kit (WDK) 10
- Windows 10 SDK

### Build Steps

1. **Clone the repository**
   ```batch
   git clone https://github.com/yourusername/Switch2-Controllers.git
   cd Switch2-Controllers\NS2Driver
   ```

2. **Build with Visual Studio**
   - Open Visual Studio 2019
   - File → Open → Folder...
   - Select `NS2Driver` folder
   - Build → Build All
   - Output: `x64\Release\NS2Driver.dll`

   **OR Build with command line:**
   ```batch
   # Open "Developer Command Prompt for VS 2019"
   msbuild /p:Configuration=Release /p:Platform=x64
   ```

3. **Sign the driver (for testing)**
   ```batch
   # Create test certificate
   makecert -r -pe -ss PrivateCertStore -n CN=NS2TestCert NS2Test.cer

   # Sign files
   signtool sign /s PrivateCertStore /n NS2TestCert /t http://timestamp.digicert.com x64\Release\NS2Driver.dll
   signtool sign /s PrivateCertStore /n NS2TestCert /t http://timestamp.digicert.com NS2Driver.inf
   ```

4. **Enable test signing & install**
   ```batch
   bcdedit /set testsigning on
   # Reboot

   cd x64\Release
   pnputil /add-driver NS2Driver.inf /install
   ```

5. **Test**
   - Connect your Nintendo controller
   - Check Device Manager → Human Interface Devices
   - Should see "Nintendo Switch Pro Controller (NS2 Driver)"

### Debug Build

```batch
msbuild /p:Configuration=Debug /p:Platform=x64
```

Use DebugView (Sysinternals) to see debug output.

---

## Troubleshooting

### Error: "The hash for the file is not present in the specified catalog file"
→ Driver not signed. Follow signing steps above.

### Error: "Test signing mode is not enabled"
→ Run `bcdedit /set testsigning on` and reboot

### Controller not detected
→ Check Bluetooth is paired, check Device Manager for errors

### Buttons/sticks don't work
→ Open `joy.cpl` to diagnose, check debug output if using Debug build

---

## Next Steps

- Read [README.md](README.md) for full documentation
- For Switch 2 support: see [SWITCH2_ADAPTATION_GUIDE.md](SWITCH2_ADAPTATION_GUIDE.md)
- Report issues on GitHub

---

**Quick Links:**
- [Full Documentation](README.md)
- [Switch 2 Adaptation Guide](SWITCH2_ADAPTATION_GUIDE.md)
- [License](../LICENSE) (if exists)
