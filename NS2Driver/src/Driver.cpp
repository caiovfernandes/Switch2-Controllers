/*++

Module Name:

    Driver.cpp

Abstract:

    This file contains the driver entry points and callbacks for the
    NS2 Nintendo Switch Pro Controller UMDF driver.

Environment:

    User-mode Driver Framework 2

--*/

#include "..\inc\Driver.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, NS2DriverDeviceAdd)
#pragma alloc_text (PAGE, NS2DriverEvtDriverContextCleanup)
#endif

//
// DriverEntry
//
// Driver entry point called by the framework when the driver is loaded
//
NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES attributes;

    //
    // Initialize tracing (ETW)
    //
    // WPP_INIT_TRACING(DriverObject, RegistryPath);

    DbgPrint(DBGPRINT_LEVEL_INFO, "NS2 Driver - DriverEntry");

    //
    // Initialize driver configuration
    //
    WDF_DRIVER_CONFIG_INIT(&config, NS2DriverDeviceAdd);
    config.EvtDriverUnload = NS2DriverEvtDriverContextCleanup;

    //
    // Create driver object
    //
    attributes.Size = sizeof(WDF_OBJECT_ATTRIBUTES);
    status = WdfDriverCreate(DriverObject,
                             RegistryPath,
                             &attributes,
                             &config,
                             WDF_NO_HANDLE);

    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfDriverCreate failed: 0x%x", status);
        // WPP_CLEANUP(DriverObject);
        return status;
    }

    DbgPrint(DBGPRINT_LEVEL_INFO, "NS2 Driver loaded successfully");

    return status;
}

//
// NS2DriverDeviceAdd
//
// Called by the framework when a device is added
//
NTSTATUS
NS2DriverDeviceAdd(
    _In_    WDFDRIVER       Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
)
{
    NTSTATUS status;
    WDF_PNPPOWER_EVENT_CALLBACKS pnpPowerCallbacks;
    WDF_OBJECT_ATTRIBUTES deviceAttributes;
    WDFDEVICE device;
    PDEVICE_CONTEXT deviceContext;
    WDF_IO_QUEUE_CONFIG queueConfig;
    WDFQUEUE queue;

    UNREFERENCED_PARAMETER(Driver);

    PAGED_CODE();

    DbgPrint(DBGPRINT_LEVEL_INFO, "NS2DriverDeviceAdd");

    //
    // Initialize PnP power callbacks
    //
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnpPowerCallbacks);
    pnpPowerCallbacks.EvtDevicePrepareHardware = NS2DeviceEvtPrepareHardware;
    pnpPowerCallbacks.EvtDeviceReleaseHardware = NS2DeviceEvtReleaseHardware;
    pnpPowerCallbacks.EvtDeviceD0Entry = NS2DeviceEvtD0Entry;
    pnpPowerCallbacks.EvtDeviceD0Exit = NS2DeviceEvtD0Exit;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &pnpPowerCallbacks);

    //
    // Initialize device attributes and create device
    //
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&deviceAttributes, DEVICE_CONTEXT);

    status = WdfDeviceCreate(&DeviceInit, &deviceAttributes, &device);
    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfDeviceCreate failed: 0x%x", status);
        return status;
    }

    //
    // Get device context and initialize
    //
    deviceContext = DeviceGetContext(device);
    RtlZeroMemory(deviceContext, sizeof(DEVICE_CONTEXT));

    //
    // Create default I/O queue
    //
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&queueConfig, WdfIoQueueDispatchParallel);
    queueConfig.EvtIoRead = NS2EvtIoRead;
    queueConfig.EvtIoWrite = NS2EvtIoWrite;
    queueConfig.EvtIoDeviceControl = NS2EvtIoDeviceControl;

    status = WdfIoQueueCreate(device,
                              &queueConfig,
                              WDF_NO_OBJECT_ATTRIBUTES,
                              &queue);

    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_ERROR, "WdfIoQueueCreate failed: 0x%x", status);
        return status;
    }

    DbgPrint(DBGPRINT_LEVEL_INFO, "Device added successfully");

    return status;
}

//
// NS2DriverEvtDriverContextCleanup
//
// Called when the driver is unloaded
//
VOID
NS2DriverEvtDriverContextCleanup(
    _In_ WDFOBJECT DriverObject
)
{
    UNREFERENCED_PARAMETER(DriverObject);

    PAGED_CODE();

    DbgPrint(DBGPRINT_LEVEL_INFO, "NS2 Driver unloading");

    // WPP_CLEANUP(WdfDriverWdmGetDriverObject((WDFDRIVER)DriverObject));
}
