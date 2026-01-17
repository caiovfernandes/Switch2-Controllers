/*++

Module Name:

    Driver.h

Abstract:

    This file contains the driver definitions for the NS2 Nintendo Switch
    Pro Controller UMDF driver. This driver acts as a filter to translate
    Nintendo Switch controller input to Xbox 360-compatible HID reports.

    SWITCH 2 ADAPTATION NOTE:
    When the Switch 2 Pro Controller is released, protocol changes will
    likely be needed in Protocol.cpp. The core driver architecture should
    remain the same.

Environment:

    User-mode Driver Framework 2

--*/

#pragma once

#include <windows.h>
#include <wdf.h>
#include <hidport.h>
#include <usb.h>
#include <wdfusb.h>
#include <initguid.h>
#include <devpkey.h>

//
// Device context
//
typedef struct _DEVICE_CONTEXT
{
    WDFUSBDEVICE UsbDevice;
    WDFUSBINTERFACE UsbInterface;
    WDFUSBPIPE InterruptInPipe;
    WDFUSBPIPE InterruptOutPipe;
    WDFREQUEST PendingReadRequest;
    WDFMEMORY ReadMemory;
    WDFWORKITEM NotificationWorkItem;
    ULONG ProductId;
    BOOLEAN IsInitialized;
    BOOLEAN IsGameCubeController;

    // Controller state
    UCHAR LastButtonState[4];
    UCHAR AxisCalibration[24];  // Calibration data from SPI
    BOOLEAN CalibrationValid;

    // For Switch 2: Add new protocol state fields here
    ULONG ProtocolVersion;  // Use this to detect Switch 1 vs Switch 2

} DEVICE_CONTEXT, *PDEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_CONTEXT, DeviceGetContext)

//
// Nintendo Switch Controller Product IDs
// SWITCH 2 NOTE: Update these when Switch 2 controller is released
//
#define NINTENDO_VENDOR_ID              0x057E
#define NINTENDO_PRODUCT_ID_PRO         0x2009
#define NINTENDO_PRODUCT_ID_JOYCON_L    0x2006
#define NINTENDO_PRODUCT_ID_JOYCON_R    0x2007
#define NINTENDO_PRODUCT_ID_GC          0x2073

// Placeholder for Switch 2 - update when known
#define NINTENDO_PRODUCT_ID_SWITCH2_PRO 0x0000  // TBD when released

//
// Function declarations
//

// Driver entry
EVT_WDF_DRIVER_DEVICE_ADD NS2DriverDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP NS2DriverEvtDriverContextCleanup;

// Device events
EVT_WDF_DEVICE_PREPARE_HARDWARE NS2DeviceEvtPrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE NS2DeviceEvtReleaseHardware;
EVT_WDF_DEVICE_D0_ENTRY NS2DeviceEvtD0Entry;
EVT_WDF_DEVICE_D0_EXIT NS2DeviceEvtD0Exit;

// I/O queue events
EVT_WDF_IO_QUEUE_IO_READ NS2EvtIoRead;
EVT_WDF_IO_QUEUE_IO_WRITE NS2EvtIoWrite;
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL NS2EvtIoDeviceControl;

// USB callbacks
EVT_WDF_USB_READER_COMPLETION_ROUTINE NS2EvtUsbInterruptPipeReadComplete;
EVT_WDF_REQUEST_COMPLETION_ROUTINE NS2EvtRequestWriteCompletionRoutine;

// Protocol functions
NTSTATUS
NS2InitializeController(
    _In_ PDEVICE_CONTEXT DeviceContext
);

NTSTATUS
NS2ParseInputReport(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ PUCHAR InputBuffer,
    _In_ SIZE_T InputBufferLength,
    _Out_ PUCHAR XboxReport,
    _Out_ SIZE_T* XboxReportLength
);

NTSTATUS
NS2SendRumbleCommand(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ UCHAR LeftMotor,
    _In_ UCHAR RightMotor
);

// Calibration functions
NTSTATUS
NS2ReadCalibrationData(
    _In_ PDEVICE_CONTEXT DeviceContext
);

SHORT
NS2NormalizeAxis(
    _In_ PDEVICE_CONTEXT DeviceContext,
    _In_ USHORT RawValue,
    _In_ UCHAR AxisIndex  // 0=LX, 1=LY, 2=RX, 3=RY
);

// HID descriptor
extern const UCHAR g_XboxHidReportDescriptor[];
extern const ULONG g_XboxHidReportDescriptorLength;

//
// Debugging macros
//
#define DBGPRINT_LEVEL_INFO  0
#define DBGPRINT_LEVEL_WARN  1
#define DBGPRINT_LEVEL_ERROR 2

#if DBG
#define DbgPrint(level, fmt, ...) \
    KdPrintEx((DPFLTR_IHVDRIVER_ID, level, "[NS2Driver] " fmt "\n", __VA_ARGS__))
#else
#define DbgPrint(level, fmt, ...)
#endif
