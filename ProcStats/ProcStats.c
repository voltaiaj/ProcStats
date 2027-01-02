#include <ntifs.h>

#define DRIVER_PREFIX "ProcStats: "
#define DRIVER_TAG 'stcP'

void DriverUnload(PDRIVER_OBJECT);
NTSTATUS ProcStatsCreateClose(PDEVICE_OBJECT, PIRP);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(RegistryPath);

	NTSTATUS status = STATUS_SUCCESS;
	PDEVICE_OBJECT DeviceObject = NULL;
	BOOLEAN symbolicLinkCreated = FALSE;

	do {
		UNICODE_STRING deviceName = RTL_CONSTANT_STRING(L"\\Device\\ProcStats");
		status = IoCreateDevice(
			DriverObject,
			0,
			&deviceName,
			FILE_DEVICE_UNKNOWN,
			FILE_DEVICE_SECURE_OPEN,
			FALSE,
			&DeviceObject
		);
		if (!NT_SUCCESS(status)) {
			KdPrint((DRIVER_PREFIX "Failed to create device (0x%08X)\n", status));
			break;
		}
		UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\DosDevices\\ProcStats");
		status = IoCreateSymbolicLink(&symbolicLinkName, &deviceName);
		if (!NT_SUCCESS(status)) {
			KdPrint((DRIVER_PREFIX "Failed to create symbolic link (0x%08X)\n", status));
			break;
		}
		symbolicLinkCreated = TRUE;
	} while (FALSE);

	if (!NT_SUCCESS(status)) {
		if (symbolicLinkCreated) {
			UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\DosDevices\\ProcStats");
			IoDeleteSymbolicLink(&symbolicLinkName);
		}
		if (DeviceObject) {
			IoDeleteDevice(DeviceObject);
		}
		return status;
	}

	DriverObject->DriverUnload = DriverUnload;
	DriverObject->MajorFunction[IRP_MJ_CREATE] = ProcStatsCreateClose;
	DriverObject->MajorFunction[IRP_MJ_CLOSE] = ProcStatsCreateClose;

	return status;
}

VOID DriverUnload(PDRIVER_OBJECT DriverObject)
{
	UNICODE_STRING symbolicLinkName = RTL_CONSTANT_STRING(L"\\??\\ProcStats");
	IoDeleteSymbolicLink(&symbolicLinkName);
	IoDeleteDevice(DriverObject->DeviceObject);
}

NTSTATUS ProcStatsCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);
	Irp->IoStatus.Status = STATUS_SUCCESS;
	Irp->IoStatus.Information = 0;
	IoCompleteRequest(Irp, IO_NO_INCREMENT);
	return STATUS_SUCCESS;
}