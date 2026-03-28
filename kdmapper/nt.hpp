#pragma once
#include <Windows.h>

/**
 * @brief Windows NT内核结构体和类型定义命名空间
 * 
 * 提供与Windows内核交互所需的结构体、类型定义和函数原型
 * 这些定义直接映射到Windows内核中的对应结构
 */
namespace nt
{
	/**
	 * @brief RTL AVL表结构体
	 * 
	 * 用于内核中的AVL树数据结构
	 */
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

	/**
	 * @brief PiDDB缓存条目结构体
	 * 
	 * 用于存储已加载驱动的缓存信息
	 * 在内核的PiDDBCacheTable中使用
	 */
	typedef struct _PiDDBCacheEntry {
		LIST_ENTRY List;
		ULONG TimeDateStamp;
		ULONG64 IoSize;
		ULONG64 DriverNameOffset;
		UNICODE_STRING DriverName;
	} PiDDBCacheEntry, * PPiDDBCacheEntry;

	/**
	 * @brief 哈希桶条目结构体
	 * 
	 * 用于ci.dll中的驱动哈希缓存
	 */
	typedef struct _HashBucketEntry {
		struct _HashBucketEntry* Next;
		UNICODE_STRING DriverName;
		ULONG Hash;
		ULONG SecurityCookie;
	} HashBucketEntry, * PHashBucketEntry;

	/**
	 * @brief 系统句柄信息结构体
	 * 
	 * 存储单个系统句柄的详细信息
	 */
	typedef struct _SYSTEM_HANDLE
	{
		ULONG ProcessId;
		BYTE ObjectTypeNumber;
		BYTE Flags;
		USHORT HandleValue;
		PVOID Object;
		ULONG GrantedAccess;
	} SYSTEM_HANDLE, * PSYSTEM_HANDLE;

	/**
	 * @brief 扩展系统句柄信息结构体
	 * 
	 * 存储系统所有句柄的完整信息
	 */
	typedef struct _SYSTEM_HANDLE_INFORMATION_EX
	{
		ULONG_PTR HandleCount;
		ULONG_PTR Reserved;
		SYSTEM_HANDLE Handles[1];
	} SYSTEM_HANDLE_INFORMATION_EX, * PSYSTEM_HANDLE_INFORMATION_EX;

	/**
	 * @brief 内存池类型枚举
	 * 
	 * 定义内核内存池的不同类型
	 */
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

	/**
	 * @brief 系统信息类枚举
	 * 
	 * 定义NtQuerySystemInformation可查询的系统信息类型
	 */
	typedef enum _SYSTEM_INFORMATION_CLASS {
		SystemBasicInformation = 0x0,
		SystemProcessorInformation = 0x1,
		SystemPerformanceInformation = 0x2,
		SystemTimeOfDayInformation = 0x3,
		SystemPathInformation = 0x4,
		SystemProcessInformation = 0x5,
		SystemCallCountInformation = 0x6,
		SystemDeviceInformation = 0x7,
		SystemProcessorPerformanceInformation = 0x8,
		SystemFlagsInformation = 0x9,
		SystemCallTimeInformation = 0xa,
		SystemModuleInformation = 0xb,
		SystemLocksInformation = 0xc,
		SystemStackTraceInformation = 0xd,
		SystemPagedPoolInformation = 0xe,
		SystemNonPagedPoolInformation = 0xf,
		SystemHandleInformation = 0x10,
		SystemObjectInformation = 0x11,
		SystemPageFileInformation = 0x12,
		SystemVdmInstemulInformation = 0x13,
		SystemVdmBopInformation = 0x14,
		SystemFileCacheInformation = 0x15,
		SystemPoolTagInformation = 0x16,
		SystemInterruptInformation = 0x17,
		SystemDpcBehaviorInformation = 0x18,
		SystemFullMemoryInformation = 0x19,
		SystemLoadGdiDriverInformation = 0x1a,
		SystemUnloadGdiDriverInformation = 0x1b,
		SystemTimeAdjustmentInformation = 0x1c,
		SystemSummaryMemoryInformation = 0x1d,
		SystemMirrorMemoryInformation = 0x1e,
		SystemPerformanceTraceInformation = 0x1f,
		SystemObsolete0 = 0x20,
		SystemExceptionInformation = 0x21,
		SystemCrashDumpStateInformation = 0x22,
		SystemKernelDebuggerInformation = 0x23,
		SystemContextSwitchInformation = 0x24,
		SystemRegistryQuotaInformation = 0x25,
		SystemExtendServiceTableInformation = 0x26,
		SystemPrioritySeperation = 0x27,
		SystemVerifierAddDriverInformation = 0x28,
		SystemVerifierRemoveDriverInformation = 0x29,
		SystemProcessorIdleInformation = 0x2a,
		SystemLegacyDriverInformation = 0x2b,
		SystemCurrentTimeZoneInformation = 0x2c,
		SystemLookasideInformation = 0x2d,
		SystemTimeSlipNotification = 0x2e,
		SystemSessionCreateNotification = 0x2f,
		SystemSessionDisconnectNotification = 0x30,
		SystemSessionConnectNotification = 0x31,
		SystemSessionShutdownNotification = 0x32,
		SystemFileCacheInformationEx = 0x33,
		SystemRangeStartInformation = 0x34,
		SystemVerifierInformation = 0x35,
		SystemVerifierThunkExtend = 0x36,
		SystemSessionProcessInformation = 0x37,
		SystemLoadGdiDriverInSystemSpace = 0x38,
		SystemNumaProcessorMap = 0x39,
		SystemPrefetcherInformation = 0x3a,
		SystemExtendedProcessInformation = 0x3b,
		SystemRecommendedSharedDataAlignment = 0x3c,
		SystemComPlusPackage = 0x3d,
		SystemNumaAvailableMemory = 0x3e,
		SystemProcessorPowerInformation = 0x3f,
		SystemEmulationBasicInformation = 0x40,
		SystemEmulationProcessorInformation = 0x41,
		SystemExtendedHandleInformation = 0x42,
		SystemLostDelayedWriteInformation = 0x43,
		SystemBigPoolInformation = 0x44,
		SystemSessionPoolTagInformation = 0x45,
		SystemSessionMappedViewInformation = 0x46,
		SystemHotpatchInformation = 0x47,
		SystemObjectSecurityMode = 0x48,
		SystemWatchdogTimerHandler = 0x49,
		SystemWatchdogTimerInformation = 0x4a,
		SystemLogicalProcessorInformation = 0x4b,
		SystemWow64SharedInformationObsolete = 0x4c,
		SystemRegisterFirmwareTableInformationHandler = 0x4d,
		SystemFirmwareTableInformation = 0x4e,
		SystemModuleInformationEx = 0x4f,
		SystemVerifierTriageInformation = 0x50,
		SystemSuperfetchInformation = 0x51,
		SystemMemoryListInformation = 0x52,
		SystemFileCacheInformationExEx = 0x53,
		SystemThreadPriorityClientIdInformation = 0x54,
		SystemCleanBootIdInformation = 0x55,
		SystemRefTraceInformation = 0x56,
		SystemSpecialPoolInformation = 0x57,
		SystemProcessIdInformation = 0x58,
		SystemErrorPortInformation = 0x59,
		SystemBootEnvironmentInformation = 0x5a,
		SystemHypervisorInformation = 0x5b,
		SystemVerifierInformationEx = 0x5c,
		SystemTimeZoneInformation = 0x5d,
		SystemImageFileExecutionOptionsInformation = 0x5e,
		SystemCoverageInformation = 0x5f,
		SystemPrefetchPatchInformation = 0x60,
		SystemVerifierFaultsInformation = 0x61,
		SystemSystemPartitionInformation = 0x62,
		SystemSystemDiskInformation = 0x63,
		SystemProcessorPerformanceDistribution = 0x64,
		SystemNumaProximityNodeInformation = 0x65,
		SystemDynamicTimeZoneInformation = 0x66,
		SystemCodeIntegrityInformation = 0x67,
		SystemProcessorMicrocodeUpdateInformation = 0x68,
		SystemProcessorBrandString = 0x69,
		SystemVirtualAddressInformation = 0x6a,
		SystemLogicalProcessorAndGroupInformation = 0x6b,
		SystemProcessorCycleTimeInformation = 0x6c,
		SystemStoreInformation = 0x6d,
		SystemRegistryAppendString = 0x6e,
		SystemAitSamplingValue = 0x6f,
		SystemVhdBootInformation = 0x70,
		SystemCpuQuotaInformation = 0x71,
		SystemNativeBasicInformation = 0x72,
		SystemErrorPortTimeouts = 0x73,
		SystemLowPriorityIoInformation = 0x74,
		SystemTpmBootEntropyInformation = 0x75,
		SystemVerifierCountersInformation = 0x76,
		SystemPagedPoolInformationEx = 0x77,
		SystemSystemPtesInformationEx = 0x78,
		SystemNodeDistanceInformation = 0x79,
		SystemAcpiAuditInformation = 0x7a,
		SystemBasicPerformanceInformation = 0x7b,
		SystemQueryPerformanceCounterInformation = 0x7c,
		SystemSessionBigPoolInformation = 0x7d,
		SystemBootGraphicsInformation = 0x7e,
		SystemScrubPhysicalMemoryInformation = 0x7f,
		SystemBadPageInformation = 0x80,
		SystemProcessorProfileControlArea = 0x81,
		SystemCombinePhysicalMemoryInformation = 0x82,
		SystemEntropyInterruptTimingInformation = 0x83,
		SystemConsoleInformation = 0x84,
		SystemPlatformBinaryInformation = 0x85,
		SystemThrottleNotificationInformation = 0x86,
		SystemHypervisorProcessorCountInformation = 0x87,
		SystemDeviceDataInformation = 0x88,
		SystemDeviceDataEnumerationInformation = 0x89,
		SystemMemoryTopologyInformation = 0x8a,
		SystemMemoryChannelInformation = 0x8b,
		SystemBootLogoInformation = 0x8c,
		SystemProcessorPerformanceInformationEx = 0x8d,
		SystemSpare0 = 0x8e,
		SystemSecureBootPolicyInformation = 0x8f,
		SystemPageFileInformationEx = 0x90,
		SystemSecureBootInformation = 0x91,
		SystemEntropyInterruptTimingRawInformation = 0x92,
		SystemPortableWorkspaceEfiLauncherInformation = 0x93,
		SystemFullProcessInformation = 0x94,
		SystemKernelDebuggerInformationEx = 0x95,
		SystemBootMetadataInformation = 0x96,
		SystemSoftRebootInformation = 0x97,
		SystemElamCertificateInformation = 0x98,
		SystemOfflineDumpConfigInformation = 0x99,
		SystemProcessorFeaturesInformation = 0x9a,
		SystemRegistryReconciliationInformation = 0x9b,
		MaxSystemInfoClass = 0x9c
	} SYSTEM_INFORMATION_CLASS;

	/**
	 * @brief 调整权限函数原型
	 * 
	 * 用于启用或禁用当前进程的特权
	 */
	typedef NTSTATUS(NTAPI* pRtlAdjustPrivilege)(
		ULONG Privilege,
		BOOLEAN Enable,
		BOOLEAN CurrentThread,
		PBOOLEAN Enabled
	);

	/**
	 * @brief NtQuerySystemInformation函数原型
	 * 
	 * 用于查询系统信息
	 */
	typedef NTSTATUS(NTAPI* pNtQuerySystemInformation)(
		SYSTEM_INFORMATION_CLASS SystemInformationClass,
		PVOID SystemInformation,
		ULONG SystemInformationLength,
		PULONG ReturnLength
	);

	/**
	 * @brief RtlAdjustPrivilege函数指针
	 * 
	 * 用于启用或禁用进程特权
	 */
	inline pRtlAdjustPrivilege RtlAdjustPrivilege = nullptr;

	/**
	 * @brief NtQuerySystemInformation函数指针
	 * 
	 * 用于查询各种系统信息
	 */
	inline pNtQuerySystemInformation NtQuerySystemInformation = nullptr;
}
