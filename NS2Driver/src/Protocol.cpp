/*++

Module Name:

    Protocol.cpp

Abstract:

    This file contains Nintendo Switch controller protocol handling,
    including input report parsing, calibration, and Xbox translation.

    *** SWITCH 2 ADAPTATION PRIMARY FILE ***

    When Switch 2 is released, this file will likely need the most updates:
    - Input report format may change
    - Button mappings may differ
    - New buttons/features may be added
    - Calibration data location/format may change

    Look for "SWITCH 2 ADAPTATION" comments throughout this file.

Environment:

    User-mode Driver Framework 2

--*/

#include "..\inc\Driver.h"

// Button bit positions from SW2 enum in Python code
// SWITCH 2 ADAPTATION: These may change for Switch 2
#define SW2_Y       0
#define SW2_X       1
#define SW2_B       2
#define SW2_A       3
#define SW2_R_SR    4
#define SW2_R_SL    5
#define SW2_R       6
#define SW2_ZR      7
#define SW2_MINUS   8
#define SW2_PLUS    9
#define SW2_RJ      10
#define SW2_LJ      11
#define SW2_HOME    12
#define SW2_CAPTURE 13
#define SW2_C       14
#define SW2_DOWN    16
#define SW2_UP      17
#define SW2_RIGHT   18
#define SW2_LEFT    19
#define SW2_L_SR    20
#define SW2_L_SL    21
#define SW2_L       22
#define SW2_ZL      23
#define SW2_GR      24
#define SW2_GL      25

// Xbox 360 HID report structure
#pragma pack(push, 1)
typedef struct _XBOX_INPUT_REPORT {
    UCHAR ReportId;           // 0x00
    UCHAR ReportSize;         // 0x14
    USHORT Buttons;           // Button bit flags
    UCHAR LeftTrigger;        // 0-255
    UCHAR RightTrigger;       // 0-255
    SHORT LeftThumbX;         // -32768 to 32767
    SHORT LeftThumbY;
    SHORT RightThumbX;
    SHORT RightThumbY;
    UCHAR Reserved[6];
} XBOX_INPUT_REPORT, *PXBOX_INPUT_REPORT;
#pragma pack(pop)

// Xbox button flags
#define XBOX_BUTTON_DPAD_UP           0x0001
#define XBOX_BUTTON_DPAD_DOWN         0x0002
#define XBOX_BUTTON_DPAD_LEFT         0x0004
#define XBOX_BUTTON_DPAD_RIGHT        0x0008
#define XBOX_BUTTON_START             0x0010
#define XBOX_BUTTON_BACK              0x0020
#define XBOX_BUTTON_LEFT_THUMB        0x0040
#define XBOX_BUTTON_RIGHT_THUMB       0x0080
#define XBOX_BUTTON_LEFT_SHOULDER     0x0100
#define XBOX_BUTTON_RIGHT_SHOULDER    0x0200
#define XBOX_BUTTON_GUIDE             0x0400
#define XBOX_BUTTON_A                 0x1000
#define XBOX_BUTTON_B                 0x2000
#define XBOX_BUTTON_X                 0x4000
#define XBOX_BUTTON_Y                 0x8000

//
// Default calibration values (from Python code)
//
#define DEFAULT_MIN     746
#define DEFAULT_CENTER  1998
#define DEFAULT_MAX     3249
#define DEFAULT_DEADZONE 90

//
// NS2InitializeController
//
// Sends initialization sequence to the controller
// SWITCH 2 ADAPTATION: Initialization may differ for Switch 2
//
NTSTATUS
NS2InitializeController(
    _In_ PDEVICE_CONTEXT DeviceContext
)
{
    NTSTATUS status;
    // Placeholder - real implementation would send BLE commands
    // to initialize the controller (enable reports, set LED, etc.)

    DbgPrint(DBGPRINT_LEVEL_INFO, "Initializing controller (ProductId: 0x%04x)",
             DeviceContext->ProductId);

    // Mark as initialized
    DeviceContext->IsInitialized = TRUE;

    return STATUS_SUCCESS;
}

//
// NS2ReadCalibrationData
//
// Reads factory calibration data from controller
// SWITCH 2 ADAPTATION: Calibration location/format may change
//
NTSTATUS
NS2ReadCalibrationData(
    _In_ PDEVICE_CONTEXT DeviceContext
)
{
    // In real implementation, would send SPI read command to address 0x603D0
    // For now, use default calibration

    DbgPrint(DBGPRINT_LEVEL_INFO, "Using default calibration data");

    // Default calibration structure (6 bytes per axis: min, center, max)
    // LX, LY, RX, RY
    RtlZeroMemory(DeviceContext->AxisCalibration, sizeof(DeviceContext->AxisCalibration));
    DeviceContext->CalibrationValid = FALSE;  // Will use defaults

    return STATUS_SUCCESS;
}

//
// NS2NormalizeAxis
//
// Normalizes axis value using calibration data
//
SHORT
NS2NormalizeAxis(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ USHORT RawValue,
    _In_ UCHAR AxisIndex
)
{
    LONG min, center, max, deadzone;
    LONG value = (LONG)RawValue;
    LONG normalized;

    // Use default calibration if not valid
    if (!DeviceContext->CalibrationValid) {
        min = DEFAULT_MIN;
        center = DEFAULT_CENTER;
        max = DEFAULT_MAX;
        deadzone = DEFAULT_DEADZONE;
    } else {
        // Parse calibration data from AxisCalibration array
        // Format: 6 bytes per axis (min:2, center:2, max:2)
        min = DEFAULT_MIN;
        center = DEFAULT_CENTER;
        max = DEFAULT_MAX;
        deadzone = DEFAULT_DEADZONE;
    }

    // Clamp to min/max
    if (value < min) value = min;
    if (value > max) value = max;

    // Apply deadzone
    if (abs(value - center) < deadzone) {
        return 0;
    }

    // Normalize to -32768..32767
    if (value >= center) {
        normalized = (LONG)(((value - center) * 32767) / (max - center));
    } else {
        normalized = (LONG)(((value - center) * 32768) / (center - min));
    }

    return (SHORT)normalized;
}

//
// NS2ParseInputReport
//
// Parses Nintendo Switch input report and converts to Xbox format
//
// SWITCH 2 ADAPTATION: This is the CRITICAL function to update for Switch 2
// The input report format will likely change. Key areas to check:
// 1. Report ID and structure
// 2. Button byte positions (currently bytes 4-7)
// 3. Stick data positions (currently bytes 10-15)
// 4. Trigger data positions (GameCube: bytes 60-61 or 12-13)
// 5. New buttons or features unique to Switch 2
//
NTSTATUS
NS2ParseInputReport(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ PUCHAR InputBuffer,
    _In_ SIZE_T InputBufferLength,
    _Out_ PUCHAR XboxReport,
    _Out_ SIZE_T* XboxReportLength
)
{
    PXBOX_INPUT_REPORT xboxReport;
    ULONG buttonState;
    USHORT rawLX, rawLY, rawRX, rawRY;
    UCHAR leftTrigger = 0, rightTrigger = 0;

    if (InputBufferLength < 16) {
        DbgPrint(DBGPRINT_LEVEL_WARN, "Input report too small: %d bytes", InputBufferLength);
        return STATUS_INVALID_PARAMETER;
    }

    // SWITCH 2 ADAPTATION: Check report ID to detect Switch 2 protocol
    // If (InputBuffer[0] == SWITCH2_REPORT_ID) { use Switch 2 parsing }

    //
    // Initialize Xbox report
    //
    xboxReport = (PXBOX_INPUT_REPORT)XboxReport;
    RtlZeroMemory(xboxReport, sizeof(XBOX_INPUT_REPORT));
    xboxReport->ReportId = 0x00;
    xboxReport->ReportSize = 0x14;

    //
    // Parse button state (bytes 4-7, little-endian)
    //
    buttonState = *(PULONG)&InputBuffer[4];

    //
    // Map Nintendo buttons to Xbox buttons
    // SWITCH 2 ADAPTATION: Button mappings may need adjustment
    //
    USHORT xboxButtons = 0;

    // Face buttons (Nintendo layout: B-A-Y-X clockwise from bottom)
    // Xbox layout: A-B-X-Y clockwise from bottom
    if (buttonState & (1 << SW2_B)) xboxButtons |= XBOX_BUTTON_A;
    if (buttonState & (1 << SW2_A)) xboxButtons |= XBOX_BUTTON_B;
    if (buttonState & (1 << SW2_Y)) xboxButtons |= XBOX_BUTTON_X;
    if (buttonState & (1 << SW2_X)) xboxButtons |= XBOX_BUTTON_Y;

    // D-Pad
    if (buttonState & (1 << SW2_UP))    xboxButtons |= XBOX_BUTTON_DPAD_UP;
    if (buttonState & (1 << SW2_DOWN))  xboxButtons |= XBOX_BUTTON_DPAD_DOWN;
    if (buttonState & (1 << SW2_LEFT))  xboxButtons |= XBOX_BUTTON_DPAD_LEFT;
    if (buttonState & (1 << SW2_RIGHT)) xboxButtons |= XBOX_BUTTON_DPAD_RIGHT;

    // Shoulder buttons
    if (buttonState & (1 << SW2_L))  xboxButtons |= XBOX_BUTTON_LEFT_SHOULDER;
    if (buttonState & (1 << SW2_R))  xboxButtons |= XBOX_BUTTON_RIGHT_SHOULDER;

    // Start/Select
    if (buttonState & (1 << SW2_PLUS))  xboxButtons |= XBOX_BUTTON_START;
    if (buttonState & (1 << SW2_MINUS)) xboxButtons |= XBOX_BUTTON_BACK;
    if (buttonState & (1 << SW2_HOME))  xboxButtons |= XBOX_BUTTON_GUIDE;

    // Stick clicks
    if (buttonState & (1 << SW2_LJ)) xboxButtons |= XBOX_BUTTON_LEFT_THUMB;
    if (buttonState & (1 << SW2_RJ)) xboxButtons |= XBOX_BUTTON_RIGHT_THUMB;

    xboxReport->Buttons = xboxButtons;

    //
    // Parse analog sticks (bytes 10-15)
    // Format: 12-bit values encoded in 3 bytes per stick
    // SWITCH 2 ADAPTATION: Stick data format may change
    //
    if (InputBufferLength >= 16) {
        rawLX = InputBuffer[10] | ((InputBuffer[11] & 0xF) << 8);
        rawLY = (InputBuffer[11] >> 4) | (InputBuffer[12] << 4);
        rawRX = InputBuffer[13] | ((InputBuffer[14] & 0xF) << 8);
        rawRY = (InputBuffer[14] >> 4) | (InputBuffer[15] << 4);

        xboxReport->LeftThumbX = NS2NormalizeAxis(DeviceContext, rawLX, 0);
        xboxReport->LeftThumbY = NS2NormalizeAxis(DeviceContext, rawLY, 1);
        xboxReport->RightThumbX = NS2NormalizeAxis(DeviceContext, rawRX, 2);
        xboxReport->RightThumbY = NS2NormalizeAxis(DeviceContext, rawRY, 3);
    }

    //
    // Parse triggers
    // GameCube controllers have analog triggers, others are digital
    // SWITCH 2 ADAPTATION: Check if Switch 2 adds analog triggers
    //
    if (DeviceContext->IsGameCubeController) {
        // Try bytes 60-61 first (full report), then 12-13 (short report)
        if (InputBufferLength >= 62) {
            leftTrigger = InputBuffer[60];
            rightTrigger = InputBuffer[61];
        } else if (InputBufferLength >= 14) {
            leftTrigger = InputBuffer[12];
            rightTrigger = InputBuffer[13];
        }

        // Digital fallback if analog data is 0
        if (leftTrigger == 0 && (buttonState & (1 << SW2_L))) {
            leftTrigger = 255;
        }
        if (rightTrigger == 0 && (buttonState & (1 << SW2_R))) {
            rightTrigger = 255;
        }

        // Apply deadzone (default 35) and threshold (default 209)
        if (leftTrigger < 35) leftTrigger = 0;
        if (leftTrigger >= 209) leftTrigger = 255;
        if (rightTrigger < 35) rightTrigger = 0;
        if (rightTrigger >= 209) rightTrigger = 255;
    } else {
        // Digital triggers for Pro Controller / Joy-Con
        leftTrigger = (buttonState & (1 << SW2_ZL)) ? 255 : 0;
        rightTrigger = (buttonState & (1 << SW2_ZR)) ? 255 : 0;
    }

    xboxReport->LeftTrigger = leftTrigger;
    xboxReport->RightTrigger = rightTrigger;

    *XboxReportLength = sizeof(XBOX_INPUT_REPORT);

    return STATUS_SUCCESS;
}

//
// NS2SendRumbleCommand
//
// Sends rumble command to the controller
// SWITCH 2 ADAPTATION: Rumble protocol may change
//
NTSTATUS
NS2SendRumbleCommand(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ UCHAR LeftMotor,
    _In_ UCHAR RightMotor
)
{
    // Placeholder - real implementation would convert Xbox rumble
    // to Nintendo rumble format and send via BLE

    DbgPrint(DBGPRINT_LEVEL_INFO, "Rumble: L=%d R=%d", LeftMotor, RightMotor);

    return STATUS_SUCCESS;
}
