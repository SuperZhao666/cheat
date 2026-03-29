#pragma once
#include <Windows.h>
#include <ntstatus.h>

#ifndef NTAPI
#define NTAPI __stdcall
#endif

#ifndef UNICODE_STRING_DEFINED
#define UNICODE_STRING_DEFINED
typedef struct _UNICODE_STRING {
	USHORT Length;
	USHORT MaximumLength;
	PWSTR Buffer;
} UNICODE_STRING, *PUNICODE_STRING;
#endif

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif

#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#endif

#ifndef STATUS_UNSUCCESSFUL
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001L)
#endif

#ifndef STATUS_INFO_LENGTH_MISMATCH
#define STATUS_INFO_LENGTH_MISMATCH ((NTSTATUS)0xC0000004L)
#endif

typedef enum _SYSTEM_INFORMATION_CLASS {
	SystemBasicInformation = 0,
	SystemModuleInformation = 11,
	SystemHandleInformation = 16,
	SystemExtendedHandleInformation = 64
} SYSTEM_INFORMATION_CLASS;

namespace nt
{
	constexpr auto SystemModuleInformation = 11;
	constexpr auto SystemExtendedHandleInformation = 64;

	typedef struct _RTL_AVL_TABLE {
		PVOID BalancedRoot;
		PVOID OrderedPointer;
		ULONG WhichOrderedElement;
		ULONG NumberGenericTableElements;
		ULONG DepthOfTree;
		ULONG DeleteCount;
		PVOID CompareRoutine;
		PVOID AllocateRoutine;
		PVOID FreeRoutine;
		PVOID TableContext;
	} RTL_AVL_TABLE, * PRTL_AVL_TABLE;

	typedef struct _PiDDBCacheEntry {
		LIST_ENTRY List;
		ULONG TimeDateStamp;
		ULONG64 IoSize;
		ULONG64 DriverNameOffset;
		UNICODE_STRING DriverName;
	} PiDDBCacheEntry, * PPiDDBCacheEntry;

	typedef struct _HashBucketEntry {
		struct _HashBucketEntry* Next;
		UNICODE_STRING DriverName;
		ULONG Hash;
		ULONG SecurityCookie;
	} HashBucketEntry, * PHashBucketEntry;

	typedef struct _SYSTEM_HANDLE
	{
		ULONG ProcessId;
		HANDLE UniqueProcessId;
		BYTE ObjectTypeNumber;
		BYTE Flags;
		USHORT HandleValue;
		PVOID Object;
		ULONG GrantedAccess;
	} SYSTEM_HANDLE, * PSYSTEM_HANDLE;

	typedef struct _SYSTEM_HANDLE_INFORMATION_EX
	{
		ULONG_PTR HandleCount;
		ULONG_PTR Reserved;
		SYSTEM_HANDLE Handles[1];
	} SYSTEM_HANDLE_INFORMATION_EX, * PSYSTEM_HANDLE_INFORMATION_EX;

	typedef struct _SYSTEM_MODULE_ENTRY {
		HANDLE Section;
		PVOID MappedBase;
		PVOID ImageBase;
		ULONG ImageSize;
		ULONG Flags;
		USHORT LoadOrderIndex;
		USHORT InitOrderIndex;
		USHORT LoadCount;
		USHORT OffsetToFileName;
		UCHAR FullPathName[256];
	} SYSTEM_MODULE_ENTRY, *PSYSTEM_MODULE_ENTRY;

	typedef struct _SYSTEM_MODULE_INFORMATION {
		ULONG Count;
		SYSTEM_MODULE_ENTRY Module[1];
	} SYSTEM_MODULE_INFORMATION, *PSYSTEM_MODULE_INFORMATION;

	typedef enum _POOL_TYPE {
		NonPagedPool,
		PagedPool,
		NonPagedPoolMustSucceed,
		DontUseThisType,
		NonPagedPoolCacheAligned,
		PagedPoolCacheAligned,
		NonPagedPoolCacheAlignedMustSucceed,
		MaxPoolType,
		NonPagedPoolBase = 0,
		PagedPoolBase = 1,
		NonPagedPoolBaseMustSucceed = 2,
		DontUseThisTypeBase = 3,
		NonPagedPoolBaseCacheAligned = 4,
		PagedPoolBaseCacheAligned = 5,
		NonPagedPoolBaseCacheAlignedMustSucceed = 6,
		MaxPoolTypeBase = 7
	} POOL_TYPE;

	typedef enum _SYSTEM_INFORMATION_CLASS_EX {
		SystemBasicInformation_Ex = 0x0,
		SystemProcessorInformation_Ex = 0x1,
		SystemPerformanceInformation_Ex = 0x2,
		SystemTimeOfDayInformation_Ex = 0x3,
		SystemPathInformation_Ex = 0x4,
		SystemProcessInformation_Ex = 0x5,
		SystemCallCountInformation_Ex = 0x6,
		SystemDeviceInformation_Ex = 0x7,
		SystemProcessorPerformanceInformation_Ex = 0x8,
		SystemFlagsInformation_Ex = 0x9,
		SystemCallTimeInformation_Ex = 0xa,
		SystemModuleInformation_Ex = 0xb,
		SystemLocksInformation_Ex = 0xc,
		SystemStackTraceInformation_Ex = 0xd,
		SystemPagedPoolInformation_Ex = 0xe,
		SystemNonPagedPoolInformation_Ex = 0xf,
		SystemHandleInformation_Ex = 0x10,
		SystemObjectInformation_Ex = 0x11,
		SystemPageFileInformation_Ex = 0x12,
		SystemVdmInstemulInformation_Ex = 0x13,
		SystemVdmBopInformation_Ex = 0x14,
		SystemFileCacheInformation_Ex = 0x15,
		SystemPoolTagInformation_Ex = 0x16,
		SystemInterruptInformation_Ex = 0x17,
		SystemDpcBehaviorInformation_Ex = 0x18,
		SystemFullMemoryInformation_Ex = 0x19,
		SystemLoadGdiDriverInformation_Ex = 0x1a,
		SystemUnloadGdiDriverInformation_Ex = 0x1b,
		SystemTimeAdjustmentInformation_Ex = 0x1c,
		SystemSummaryMemoryInformation_Ex = 0x1d,
		SystemMirrorMemoryInformation_Ex = 0x1e,
		SystemPerformanceTraceInformation_Ex = 0x1f,
		SystemObsolete0_Ex = 0x20,
		SystemExceptionInformation_Ex = 0x21,
		SystemCrashDumpStateInformation_Ex = 0x22,
		SystemKernelDebuggerInformation_Ex = 0x23,
		SystemContextSwitchInformation_Ex = 0x24,
		SystemRegistryQuotaInformation_Ex = 0x25,
		SystemExtendServiceTableInformation_Ex = 0x26,
		SystemPrioritySeperation_Ex = 0x27,
		SystemVerifierAddDriverInformation_Ex = 0x28,
		SystemVerifierRemoveDriverInformation_Ex = 0x29,
		SystemProcessorIdleInformation_Ex = 0x2a,
		SystemLegacyDriverInformation_Ex = 0x2b,
		SystemCurrentTimeZoneInformation_Ex = 0x2c,
		SystemLookasideInformation_Ex = 0x2d,
		SystemTimeSlipNotification_Ex = 0x2e,
		SystemSessionCreateNotification_Ex = 0x2f,
		SystemSessionDisconnectNotification_Ex = 0x30,
		SystemSessionConnectNotification_Ex = 0x31,
		SystemSessionShutdownNotification_Ex = 0x32,
		SystemFileCacheInformationEx_Ex = 0x33,
		SystemRangeStartInformation_Ex = 0x34,
		SystemVerifierInformation_Ex = 0x35,
		SystemVerifierThunkExtend_Ex = 0x36,
		SystemSessionProcessInformation_Ex = 0x37,
		SystemLoadGdiDriverInSystemSpace_Ex = 0x38,
		SystemNumaProcessorMap_Ex = 0x39,
		SystemPrefetcherInformation_Ex = 0x3a,
		SystemExtendedProcessInformation_Ex = 0x3b,
		SystemRecommendedSharedDataAlignment_Ex = 0x3c,
		SystemComPlusPackage_Ex = 0x3d,
		SystemNumaAvailableMemory_Ex = 0x3e,
		SystemProcessorPowerInformation_Ex = 0x3f,
		SystemEmulationBasicInformation_Ex = 0x40,
		SystemEmulationProcessorInformation_Ex = 0x41,
		SystemExtendedHandleInformation_Ex = 0x42,
		SystemLostDelayedWriteInformation_Ex = 0x43,
		SystemBigPoolInformation_Ex = 0x44,
		SystemSessionPoolTagInformation_Ex = 0x45,
		SystemSessionMappedViewInformation_Ex = 0x46,
		SystemHotpatchInformation_Ex = 0x47,
		SystemObjectSecurityMode_Ex = 0x48,
		SystemWatchdogTimerHandler_Ex = 0x49,
		SystemWatchdogTimerInformation_Ex = 0x4a,
		SystemLogicalProcessorInformation_Ex = 0x4b,
		SystemWow64SharedInformationObsolete_Ex = 0x4c,
		SystemRegisterFirmwareTableInformationHandler_Ex = 0x4d,
		SystemFirmwareTableInformation_Ex = 0x4e,
		SystemModuleInformationEx_Ex = 0x4f,
		SystemVerifierTriageInformation_Ex = 0x50,
		SystemSuperfetchInformation_Ex = 0x51,
		SystemMemoryListInformation_Ex = 0x52,
		SystemFileCacheInformationExEx_Ex = 0x53,
		SystemThreadPriorityClientIdInformation_Ex = 0x54,
		SystemCleanBootIdInformation_Ex = 0x55,
		SystemRefTraceInformation_Ex = 0x56,
		SystemSpecialPoolInformation_Ex = 0x57,
		SystemProcessIdInformation_Ex = 0x58,
		SystemErrorPortInformation_Ex = 0x59,
		SystemBootEnvironmentInformation_Ex = 0x5a,
		SystemHypervisorInformation_Ex = 0x5b,
		SystemVerifierInformationEx_Ex = 0x5c,
		SystemTimeZoneInformation_Ex = 0x5d,
		SystemImageFileExecutionOptionsInformation_Ex = 0x5e,
		SystemCoverageInformation_Ex = 0x5f,
		SystemPrefetchPatchInformation_Ex = 0x60,
		SystemVerifierFaultsInformation_Ex = 0x61,
		SystemSystemPartitionInformation_Ex = 0x62,
		SystemSystemDiskInformation_Ex = 0x63,
		SystemProcessorPerformanceDistribution_Ex = 0x64,
		SystemNumaProximityNodeInformation_Ex = 0x65,
		SystemDynamicTimeZoneInformation_Ex = 0x66,
		SystemCodeIntegrityInformation_Ex = 0x67,
		SystemProcessorMicrocodeUpdateInformation_Ex = 0x68,
		SystemProcessorBrandString_Ex = 0x69,
		SystemVirtualAddressInformation_Ex = 0x6a,
		SystemLogicalProcessorAndGroupInformation_Ex = 0x6b,
		SystemProcessorCycleTimeInformation_Ex = 0x6c,
		SystemStoreInformation_Ex = 0x6d,
		SystemRegistryAppendString_Ex = 0x6e,
		SystemAitSamplingValue_Ex = 0x6f,
		SystemVhdBootInformation_Ex = 0x70,
		SystemCpuQuotaInformation_Ex = 0x71,
		SystemNativeBasicInformation_Ex = 0x72,
		SystemErrorPortTimeouts_Ex = 0x73,
		SystemLowPriorityIoInformation_Ex = 0x74,
		SystemTpmBootEntropyInformation_Ex = 0x75,
		SystemVerifierCountersInformation_Ex = 0x76,
		SystemPagedPoolInformationEx_Ex = 0x77,
		SystemSystemPtesInformationEx_Ex = 0x78,
		SystemNodeDistanceInformation_Ex = 0x79,
		SystemAcpiAuditInformation_Ex = 0x7a,
		SystemBasicPerformanceInformation_Ex = 0x7b,
		SystemQueryPerformanceCounterInformation_Ex = 0x7c,
		SystemSessionBigPoolInformation_Ex = 0x7d,
		SystemBootGraphicsInformation_Ex = 0x7e,
		SystemScrubPhysicalMemoryInformation_Ex = 0x7f,
		SystemBadPageInformation_Ex = 0x80,
		SystemProcessorProfileControlArea_Ex = 0x81,
		SystemCombinePhysicalMemoryInformation_Ex = 0x82,
		SystemEntropyInterruptTimingInformation_Ex = 0x83,
		SystemConsoleInformation_Ex = 0x84,
		SystemPlatformBinaryInformation_Ex = 0x85,
		SystemThrottleNotificationInformation_Ex = 0x86,
		SystemHypervisorProcessorCountInformation_Ex = 0x87,
		SystemDeviceDataInformation_Ex = 0x88,
		SystemDeviceDataEnumerationInformation_Ex = 0x89,
		SystemMemoryTopologyInformation_Ex = 0x8a,
		SystemMemoryChannelInformation_Ex = 0x8b,
		SystemBootLogoInformation_Ex = 0x8c,
		SystemProcessorPerformanceInformationEx_Ex = 0x8d,
		SystemSpare0_Ex = 0x8e,
		SystemSecureBootPolicyInformation_Ex = 0x8f,
		SystemPageFileInformationEx_Ex = 0x90,
		SystemSecureBootInformation_Ex = 0x91,
		SystemEntropyInterruptTimingRawInformation_Ex = 0x92,
		SystemPortableWorkspaceEfiLauncherInformation_Ex = 0x93,
		SystemFullProcessInformation_Ex = 0x94,
		SystemKernelDebuggerInformationEx_Ex = 0x95,
		SystemBootMetadataInformation_Ex = 0x96,
		SystemSoftRebootInformation_Ex = 0x97,
		SystemElamCertificateInformation_Ex = 0x98,
		SystemOfflineDumpConfigInformation_Ex = 0x99,
		SystemProcessorFeaturesInformation_Ex = 0x9a,
		SystemRegistryReconciliationInformation_Ex = 0x9b,
		MaxSystemInfoClass_Ex = 0x9c
	} SYSTEM_INFORMATION_CLASS_EX;

	typedef LONG(NTAPI* pNtQuerySystemInformation)(
		ULONG SystemInformationClass,
		PVOID SystemInformation,
		ULONG SystemInformationLength,
		PULONG ReturnLength
	);

	inline pNtQuerySystemInformation NtQuerySystemInformation = nullptr;
}
