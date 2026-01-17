/*++

Module Name:

    IoQueue.cpp

Abstract:

    This file contains I/O queue event handlers for read, write, and
    device control operations.

Environment:

    User-mode Driver Framework 2

--*/

#include "..\inc\Driver.h"

//
// NS2EvtUsbInterruptPipeReadComplete
//
// Called when data is received from the controller
//
VOID
NS2EvtUsbInterruptPipeReadComplete(
    _In_ WDFUSBPIPE Pipe,
    _In_ WDFMEMORY Buffer,
    _In_ size_t NumBytesTransferred,
    _In_ WDFCONTEXT Context
)
{
    NTSTATUS status;
    PDEVICE_CONTEXT deviceContext = (PDEVICE_CONTEXT)Context;
    PUCHAR inputBuffer;
    UCHAR xboxReport[sizeof(XBOX_INPUT_REPORT)];
    SIZE_T xboxReportLength;
    WDFREQUEST request;

    UNREFERENCED_PARAMETER(Pipe);

    if (NumBytesTransferred == 0) {
        return;
    }

    inputBuffer = (PUCHAR)WdfMemoryGetBuffer(Buffer, NULL);

    //
    // Parse Nintendo input and convert to Xbox format
    //
    status = NS2ParseInputReport(deviceContext,
                                  inputBuffer,
                                  NumBytesTransferred,
                                  xboxReport,
                                  &xboxReportLength);

    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_WARN, "Failed to parse input report: 0x%x", status);
        return;
    }

    //
    // Complete any pending read request with the Xbox report
    //
    status = WdfIoQueueRetrieveNextRequest(
        WdfDeviceGetDefaultQueue(WdfObjectContextGetObject(deviceContext)),
        &request);

    if (NT_SUCCESS(status)) {
        PVOID outputBuffer;
        size_t outputBufferLength;

        status = WdfRequestRetrieveOutputBuffer(request,
                                                 xboxReportLength,
                                                 &outputBuffer,
                                                 &outputBufferLength);

        if (NT_SUCCESS(status)) {
            RtlCopyMemory(outputBuffer, xboxReport, xboxReportLength);
            WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, xboxReportLength);
        } else {
            WdfRequestComplete(request, status);
        }
    }
}

//
// NS2EvtIoRead
//
// Handles read requests from applications
//
VOID
NS2EvtIoRead(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t Length
)
{
    NTSTATUS status;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(Length);

    //
    // Queue the request - it will be completed when input data arrives
    // from NS2EvtUsbInterruptPipeReadComplete
    //
    // For now, just complete with STATUS_PENDING indication
    // Real implementation would hold request until data arrives
    //
    status = WdfRequestForwardToIoQueue(Request,
                                         Queue);

    if (!NT_SUCCESS(status)) {
        WdfRequestComplete(Request, status);
    }
}

//
// NS2EvtIoWrite
//
// Handles write requests (rumble/output reports)
//
VOID
NS2EvtIoWrite(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t Length
)
{
    NTSTATUS status;
    PVOID inputBuffer;
    size_t inputBufferLength;
    PDEVICE_CONTEXT deviceContext;
    WDFDEVICE device;

    UNREFERENCED_PARAMETER(Queue);

    device = WdfIoQueueGetDevice(Queue);
    deviceContext = DeviceGetContext(device);

    if (Length == 0) {
        WdfRequestComplete(Request, STATUS_INVALID_PARAMETER);
        return;
    }

    status = WdfRequestRetrieveInputBuffer(Request,
                                            1,
                                            &inputBuffer,
                                            &inputBufferLength);

    if (!NT_SUCCESS(status)) {
        WdfRequestComplete(Request, status);
        return;
    }

    //
    // Parse Xbox output report (rumble)
    // Xbox rumble format: byte 0 = left motor, byte 1 = right motor
    //
    if (inputBufferLength >= 2) {
        PUCHAR rumbleData = (PUCHAR)inputBuffer;

        status = NS2SendRumbleCommand(deviceContext,
                                       rumbleData[0],  // Left motor
                                       rumbleData[1]); // Right motor
    } else {
        status = STATUS_INVALID_PARAMETER;
    }

    WdfRequestComplete(Request, status);
}

//
// NS2EvtIoDeviceControl
//
// Handles device I/O control requests
//
VOID
NS2EvtIoDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode
)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    WDFDEVICE device;
    PDEVICE_CONTEXT deviceContext;
    size_t bytesReturned = 0;

    UNREFERENCED_PARAMETER(InputBufferLength);
    UNREFERENCED_PARAMETER(OutputBufferLength);

    device = WdfIoQueueGetDevice(Queue);
    deviceContext = DeviceGetContext(device);

    switch (IoControlCode) {
        //
        // HID-specific IOCTLs would be handled here
        // For example: IOCTL_HID_GET_DEVICE_DESCRIPTOR,
        // IOCTL_HID_GET_REPORT_DESCRIPTOR, etc.
        //
        case IOCTL_HID_GET_DEVICE_DESCRIPTOR:
            DbgPrint(DBGPRINT_LEVEL_INFO, "IOCTL_HID_GET_DEVICE_DESCRIPTOR");
            // Return HID device descriptor
            status = STATUS_NOT_IMPLEMENTED;
            break;

        case IOCTL_HID_GET_REPORT_DESCRIPTOR:
            DbgPrint(DBGPRINT_LEVEL_INFO, "IOCTL_HID_GET_REPORT_DESCRIPTOR");
            // Return Xbox HID report descriptor
            if (OutputBufferLength >= g_XboxHidReportDescriptorLength) {
                PVOID outputBuffer;
                status = WdfRequestRetrieveOutputBuffer(Request,
                                                         g_XboxHidReportDescriptorLength,
                                                         &outputBuffer,
                                                         NULL);
                if (NT_SUCCESS(status)) {
                    RtlCopyMemory(outputBuffer,
                                   g_XboxHidReportDescriptor,
                                   g_XboxHidReportDescriptorLength);
                    bytesReturned = g_XboxHidReportDescriptorLength;
                }
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;

        default:
            DbgPrint(DBGPRINT_LEVEL_INFO, "Unhandled IOCTL: 0x%08x", IoControlCode);
            break;
    }

    WdfRequestCompleteWithInformation(Request, status, bytesReturned);
}

//
// NS2EvtRequestWriteCompletionRoutine
//
// Called when a write request (output report) completes
//
VOID
NS2EvtRequestWriteCompletionRoutine(
    _In_ WDFREQUEST Request,
    _In_ WDFIOTARGET Target,
    _In_ PWDF_REQUEST_COMPLETION_PARAMS Params,
    _In_ WDFCONTEXT Context
)
{
    NTSTATUS status;

    UNREFERENCED_PARAMETER(Target);
    UNREFERENCED_PARAMETER(Context);

    status = Params->IoStatus.Status;

    if (!NT_SUCCESS(status)) {
        DbgPrint(DBGPRINT_LEVEL_WARN, "Write request failed: 0x%x", status);
    }

    WdfRequestComplete(Request, status);
}
