/*++

Module Name:

    Device.cpp

Abstract:

    This file contains device-specific functions including hardware
    preparation, USB configuration, and power management.

Environment:

    User-mode Driver Framework 2

--*/

#include "..\inc\Driver.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text (PAGE, NS2DeviceEvtPrepareHardware)
#pragma alloc_text (PAGE, NS2DeviceEvtReleaseHardware)
#endif

//
// NS2DeviceEvtPrepareHardware
//
// Called when the device is being prepared for use
//
NTSTATUS
NS2DeviceEvtPrepareHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST ResourcesRaw,
    _In_ WDFCMRESLIST ResourcesTranslated
)
{
    NTSTATUS status;
    PDEVICE_CONTEXT deviceContext;
    WDF_USB_DEVICE_SELECT_CONFIG_PARAMS configParams;
    WDF_USB_CONTINUOUS_READER_CONFIG readerConfig;
    WDF_USB_DEVICE_INFORMATION deviceInfo;
    UCHAR interfaceIndex;
    UCHAR pipeIndex;
    WDF_USB_PIPE_INFORMATION pipeInfo;

    UNREFERENCED_PARAMETER(ResourcesRaw);
    UNREFERENCED_PARAMETER(ResourcesTranslated);

    PAGED_CODE();

    DbgPrint(DBGPRINT_LEVEL_INFO, "PrepareHardware");

    deviceContext = DeviceGetContext(Device);

    //
    // Create USB device handle
    //
    status = WdfUsbTargetDeviceCreateWithParameters(Device,
                                                     WDF_NO_OBJECT_ATTRIBUTES,
                                                     &deviceContext->UsbDevice,
                                                     NULL);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfUsbTargetDeviceCreateWithParameters failed: 0x%x", status);
        return status;
    }

    //
    // Get device information
    //
    WDF_USB_DEVICE_INFORMATION_INIT(&deviceInfo);
    status = WdfUsbTargetDeviceQueryDeviceInformation(deviceContext->UsbDevice, &deviceInfo);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfUsbTargetDeviceQueryDeviceInformation failed: 0x%x", status);
        return status;
    }

    //
    // Verify this is a Nintendo device
    // SWITCH 2 ADAPTATION: Add new Product ID check when available
    //
    if (deviceInfo.Traits & WDF_USB_DEVICE_TRAIT_SELF_POWERED) {
        DbgPrint(DBGPRINT_LEVEL_INFO, "Device is self-powered");
    }

    deviceContext->ProductId = deviceInfo.ProductId;

    // Check if this is a supported controller
    switch (deviceContext->ProductId) {
        case NINTENDO_PRODUCT_ID_PRO:
            DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: Switch Pro Controller");
            deviceContext->IsGameCubeController = FALSE;
            break;

        case NINTENDO_PRODUCT_ID_JOYCON_L:
            DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: Joy-Con (L)");
            deviceContext->IsGameCubeController = FALSE;
            break;

        case NINTENDO_PRODUCT_ID_JOYCON_R:
            DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: Joy-Con (R)");
            deviceContext->IsGameCubeController = FALSE;
            break;

        case NINTENDO_PRODUCT_ID_GC:
            DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: GameCube Controller");
            deviceContext->IsGameCubeController = TRUE;
            break;

        // SWITCH 2 ADAPTATION: Add case for Switch 2 controller
        // case NINTENDO_PRODUCT_ID_SWITCH2_PRO:
        //     DbgPrint(DBGPRINT_LEVEL_INFO, "Detected: Switch 2 Pro Controller");
        //     deviceContext->IsGameCubeController = FALSE;
        //     deviceContext->ProtocolVersion = 2;  // Mark as version 2
        //     break;

        default:
            DbgPrint(DBGPRINT_LEVEL_WARN, "Unknown product ID: 0x%04x", deviceContext->ProductId);
            // Continue anyway - might be Switch 2 or new variant
            deviceContext->IsGameCubeController = FALSE;
            break;
    }

    //
    // Select device configuration
    //
    WDF_USB_DEVICE_SELECT_CONFIG_PARAMS_INIT_SINGLE_INTERFACE(&configParams);

    status = WdfUsbTargetDeviceSelectConfig(deviceContext->UsbDevice,
                                            WDF_NO_OBJECT_ATTRIBUTES,
                                            &configParams);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfUsbTargetDeviceSelectConfig failed: 0x%x", status);
        return status;
    }

    deviceContext->UsbInterface = configParams.Types.SingleInterface.ConfiguredUsbInterface;

    //
    // Find interrupt pipes (IN and OUT)
    //
    UCHAR numPipes = WdfUsbInterfaceGetNumConfiguredPipes(deviceContext->UsbInterface);

    for (pipeIndex = 0; pipeIndex < numPipes; pipeIndex++) {
        WDF_USB_PIPE_INFORMATION_INIT(&pipeInfo);

        WDFUSBPIPE pipe = WdfUsbInterfaceGetConfiguredPipe(
            deviceContext->UsbInterface,
            pipeIndex,
            &pipeInfo);

        if (WdfUsbPipeTypeInterrupt == pipeInfo.PipeType) {
            if (WdfUsbTargetPipeIsInEndpoint(pipe)) {
                DbgPrint(DBGPRINT_LEVEL_INFO, "Found Interrupt IN pipe");
                deviceContext->InterruptInPipe = pipe;
            } else {
                DbgPrint(DBGPRINT_LEVEL_INFO, "Found Interrupt OUT pipe");
                deviceContext->InterruptOutPipe = pipe;
            }
        }
    }

    if (deviceContext->InterruptInPipe == NULL) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "No Interrupt IN pipe found");
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }

    //
    // Configure continuous reader for interrupt IN pipe
    //
    WDF_USB_CONTINUOUS_READER_CONFIG_INIT(&readerConfig,
                                          NS2EvtUsbInterruptPipeReadComplete,
                                          deviceContext,
                                          64);  // Max packet size for Nintendo controllers

    status = WdfUsbTargetPipeConfigContinuousReader(deviceContext->InterruptInPipe,
                                                     &readerConfig);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfUsbTargetPipeConfigContinuousReader failed: 0x%x", status);
        return status;
    }

    DbgPrint(DBGPRINT_LEVEL_INFO, "Hardware prepared successfully");

    return STATUS_SUCCESS;
}

//
// NS2DeviceEvtReleaseHardware
//
// Called when the device is being removed
//
NTSTATUS
NS2DeviceEvtReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST ResourcesTranslated
)
{
    PDEVICE_CONTEXT deviceContext;

    UNREFERENCED_PARAMETER(ResourcesTranslated);

    PAGED_CODE();

    DbgPrint(DBGPRINT_LEVEL_INFO, "ReleaseHardware");

    deviceContext = DeviceGetContext(Device);

    // Cleanup is automatic with WDF

    return STATUS_SUCCESS;
}

//
// NS2DeviceEvtD0Entry
//
// Called when the device enters D0 (working) power state
//
NTSTATUS
NS2DeviceEvtD0Entry(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE PreviousState
)
{
    NTSTATUS status;
    PDEVICE_CONTEXT deviceContext;

    UNREFERENCED_PARAMETER(PreviousState);

    DbgPrint(DBGPRINT_LEVEL_INFO, "D0Entry");

    deviceContext = DeviceGetContext(Device);

    //
    // Initialize controller (send initialization sequence)
    // SWITCH 2 ADAPTATION: May need different initialization sequence
    //
    status = NS2InitializeController(deviceContext);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_WARN, "Controller initialization failed: 0x%x", status);
        // Continue anyway - some features may not work
    }

    //
    // Read calibration data
    //
    status = NS2ReadCalibrationData(deviceContext);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_WARN, "Failed to read calibration: 0x%x", status);
        // Use default calibration
        deviceContext->CalibrationValid = FALSE;
    }

    return STATUS_SUCCESS;
}

//
// NS2DeviceEvtD0Exit
//
// Called when the device exits D0 power state
//
NTSTATUS
NS2DeviceEvtD0Exit(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE TargetState
)
{
    PDEVICE_CONTEXT deviceContext;

    UNREFERENCED_PARAMETER(TargetState);

    DbgPrint(DBGPRINT_LEVEL_INFO, "D0Exit");

    deviceContext = DeviceGetContext(Device);

    // Stop any pending operations

    return STATUS_SUCCESS;
}
