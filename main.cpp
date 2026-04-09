#include <ntddk.h>
#include <kbdmou.h>
#include <ntddkbd.h>

#define DRIVER_PREFIX "KeyFilter: "

PDEVICE_OBJECT LowerKeyboardDevice = NULL;

VOID DriverUnload(PDRIVER_OBJECT DriverObject);
NTSTATUS DispatchPassThrough(PDEVICE_OBJECT DeviceObject, PIRP Irp);
NTSTATUS DispatchRead(PDEVICE_OBJECT DeviceObject, PIRP Irp);

VOID ReadCompletion(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PVOID Context
);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    UNREFERENCED_PARAMETER(RegistryPath);

    DbgPrint(DRIVER_PREFIX "Driver Loaded\n");

    for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
    {
        DriverObject->MajorFunction[i] = DispatchPassThrough;
    }

    DriverObject->MajorFunction[IRP_MJ_READ] = DispatchRead;
    DriverObject->DriverUnload = DriverUnload;

    return STATUS_SUCCESS;
}

VOID DriverUnload(PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);

    DbgPrint(DRIVER_PREFIX "Driver Unloaded\n");

    if (LowerKeyboardDevice)
    {
        IoDetachDevice(LowerKeyboardDevice);
    }
}

NTSTATUS DispatchPassThrough(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    IoSkipCurrentIrpStackLocation(Irp);
    return IoCallDriver(LowerKeyboardDevice, Irp);
}

NTSTATUS DispatchRead(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    IoCopyCurrentIrpStackLocationToNext(Irp);

    IoSetCompletionRoutine(
        Irp,
        (PIO_COMPLETION_ROUTINE)ReadCompletion,
        NULL,
        TRUE,
        TRUE,
        TRUE
    );

    return IoCallDriver(LowerKeyboardDevice, Irp);
}

VOID ReadCompletion(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PVOID Context
)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Context);

    if (Irp->IoStatus.Status == STATUS_SUCCESS)
    {
        PKEYBOARD_INPUT_DATA keys =(PKEYBOARD_INPUT_DATA)Irp->AssociatedIrp.SystemBuffer;

        ULONG count = Irp->IoStatus.Information / sizeof(KEYBOARD_INPUT_DATA);

        for (ULONG i = 0; i < count; i++)
        {
            DbgPrint(DRIVER_PREFIX "Key: %x Flags: %x\n", keys[i].MakeCode, keys[i].Flags);
        }
    }
}