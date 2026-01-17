/*++

Module Name:

    HidDescriptor.cpp

Abstract:

    This file contains the HID report descriptor for Xbox 360-compatible
    gamepad. This descriptor tells Windows what type of device this is
    and the format of input/output reports.

    SWITCH 2 ADAPTATION: If Switch 2 adds new features (e.g., touchpad,
    gyro, additional buttons), you may want to extend this descriptor
    to expose those features while maintaining Xbox compatibility.

Environment:

    User-mode Driver Framework 2

--*/

#include "..\inc\Driver.h"

//
// Xbox 360 Controller HID Report Descriptor
//
// This descriptor defines a standard gamepad with:
// - 15 buttons (A, B, X, Y, LB, RB, Start, Back, Guide, LThumb, RThumb, DPad x4)
// - 2 analog triggers (0-255)
// - 2 analog sticks (X/Y each, -32768 to 32767)
//
// This matches the Xbox 360 controller layout that Windows recognizes natively.
//
const UCHAR g_XboxHidReportDescriptor[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x05,        // Usage (Game Pad)
    0xA1, 0x01,        // Collection (Application)

    0x85, 0x00,        //   Report ID (0)

    // Buttons (15 buttons)
    0x05, 0x09,        //   Usage Page (Button)
    0x19, 0x01,        //   Usage Minimum (Button 1)
    0x29, 0x0F,        //   Usage Maximum (Button 15)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x0F,        //   Report Count (15)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)

    // Padding (1 bit to make 16 bits total)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x01,        //   Input (Constant)

    // Triggers (2 bytes, 0-255)
    0x05, 0x01,        //   Usage Page (Generic Desktop)
    0x09, 0x32,        //   Usage (Z) - Left Trigger
    0x09, 0x35,        //   Usage (Rz) - Right Trigger
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x02,        //   Report Count (2)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)

    // Left Stick X/Y (-32768 to 32767)
    0x05, 0x01,        //   Usage Page (Generic Desktop)
    0x09, 0x30,        //   Usage (X)
    0x09, 0x31,        //   Usage (Y)
    0x16, 0x00, 0x80,  //   Logical Minimum (-32768)
    0x26, 0xFF, 0x7F,  //   Logical Maximum (32767)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x02,        //   Report Count (2)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)

    // Right Stick X/Y (-32768 to 32767)
    0x09, 0x33,        //   Usage (Rx)
    0x09, 0x34,        //   Usage (Ry)
    0x16, 0x00, 0x80,  //   Logical Minimum (-32768)
    0x26, 0xFF, 0x7F,  //   Logical Maximum (32767)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x02,        //   Report Count (2)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)

    // Output Report (Rumble)
    0x85, 0x00,        //   Report ID (0)
    0x05, 0x0F,        //   Usage Page (Physical Interface)
    0x09, 0x21,        //   Usage (Set Effect Report)
    0xA1, 0x02,        //   Collection (Logical)

    0x09, 0x97,        //     Usage (DC Enable Actuators)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x00,  //     Logical Maximum (255)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x02,        //     Report Count (2) - Left/Right motors
    0x91, 0x02,        //     Output (Data, Variable, Absolute)

    0xC0,              //   End Collection
    0xC0,              // End Collection
};

const ULONG g_XboxHidReportDescriptorLength = sizeof(g_XboxHidReportDescriptor);
