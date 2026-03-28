/**
 * @file AntiDebug.hpp
 * @brief 反调试检测模块
 * 
 * 提供多种反调试检测方法，用于检测程序是否正在被调试器附加或分析。
 * 包括 PEB 检测、硬件断点检测、远程调试器检测、时间检测等技术。
 */
#pragma once

#include <Windows.h>
#include <winternl.h>
#include <intrin.h>
#include <TlHelp32.h>
#include "../skStr.h"

namespace AntiDebug
{
    namespace Detail
    {
        /**
         * @brief PEB (Process Environment Block) 结构体定义
         * 
         * 包含进程环境信息，其中 BeingDebugged 字段用于检测是否被调试
         */
        struct PEB
        {
            BYTE InheritedAddressSpace;      // 继承地址空间标志
            BYTE ReadImageFileExecOptions;   // 读取镜像文件执行选项
            BYTE BeingDebugged;              // 是否正在被调试 (关键字段)
            BYTE SpareBool;                  // 保留字段
            HANDLE Mutant;                   // 互斥体句柄
            PVOID ImageBaseAddress;          // 镜像基址
            PVOID Ldr;                       // 加载器数据
            PVOID ProcessParameters;         // 进程参数
            PVOID SubSystemData;             // 子系统数据
            PVOID ProcessHeap;               // 进程堆
            PVOID FastPebLock;               // PEB 快速锁
            PVOID AtlThunkSListPtr;          // ATL Thunk 列表指针
            PVOID IFEOKey;                   // 映像文件执行选项键
            PVOID CrossProcessFlags;         // 跨进程标志
            ULONG_PTR KernelCallbackTable;   // 内核回调表
            ULONG SystemReserved;            // 系统保留
            ULONG AtlThunkSListPtr32;        // ATL Thunk 列表指针 (32位)
            PVOID ApiSetMap;                 // API 集合映射
            ULONG TlsExpansionCounter;       // TLS 扩展计数器
            PVOID TlsBitmap;                 // TLS 位图
            ULONG TlsBitmapBits[2];          // TLS 位图位
            PVOID ReadOnlySharedMemoryBase;  // 只读共享内存基址
            PVOID HotpatchInformation;       // 热补丁信息
            PVOID ReadOnlyStaticServerData;  // 只读静态服务器数据
            PVOID AnsiCodePageData;          // ANSI 代码页数据
            PVOID OemCodePageData;           // OEM 代码页数据
            PVOID UnicodeCaseTableData;      // Unicode 大小写表数据
            ULONG NumberOfProcessors;        // 处理器数量
            ULONG NtGlobalFlag;              // NT 全局标志 (关键字段)
            LARGE_INTEGER CriticalSectionTimeout;  // 临界区超时
            SIZE_T HeapSegmentReserve;       // 堆段保留大小
            SIZE_T HeapSegmentCommit;        // 堆段提交大小
            SIZE_T HeapDeCommitTotalFreeThreshold;  // 堆解提交总空闲阈值
            SIZE_T HeapDeCommitFreeBlockThreshold;  // 堆解提交空闲块阈值
            ULONG NumberOfHeaps;             // 堆数量
            ULONG MaximumNumberOfHeaps;      // 最大堆数量
            PVOID* ProcessHeaps;             // 进程堆数组
            PVOID GdiSharedHandleTable;      // GDI 共享句柄表
            PVOID ProcessStarterHelper;      // 进程启动助手
            ULONG GdiDCAttributeList;        // GDI DC 属性列表
            PVOID LoaderLock;                // 加载器锁
            ULONG OSMajorVersion;            // 操作系统主版本
            ULONG OSMinorVersion;            // 操作系统次版本
            WORD OSBuildNumber;              // 操作系统构建号
            WORD OSCSDVersion;               // 操作系统 CSD 版本
            ULONG OSPlatformId;              // 操作系统平台 ID
            ULONG ImageSubsystem;            // 镜像子系统
            ULONG ImageSubsystemMajorVersion;  // 镜像子系统主版本
            ULONG ImageSubsystemMinorVersion;  // 镜像子系统次版本
            ULONG_PTR ImageProcessAffinityMask;  // 镜像进程亲和性掩码
            ULONG GdiHandleBuffer[60];       // GDI 句柄缓冲区
            PVOID PostProcessInitRoutine;    // 后处理初始化例程
            PVOID TlsExpansionBitmap;        // TLS 扩展位图
            ULONG TlsExpansionBitmapBits[32];  // TLS 扩展位图位
            ULONG SessionId;                 // 会话 ID
            ULARGE_INTEGER AppCompatFlags;   // 应用兼容性标志
            ULARGE_INTEGER AppCompatFlagsUser;  // 用户应用兼容性标志
            PVOID pShimData;                 // Shim 数据指针
            PVOID AppCompatInfo;             // 应用兼容性信息
            UNICODE_STRING CSDVersion;       // CSD 版本字符串
            PVOID ActivationContextData;     // 激活上下文数据
            PVOID ProcessAssemblyStorageMap;  // 进程程序集存储映射
            PVOID SystemDefaultActivationContextData;  // 系统默认激活上下文数据
            PVOID SystemAssemblyStorageMap;  // 系统程序集存储映射
            SIZE_T MinimumStackCommit;       // 最小栈提交
            PVOID* FlsCallback;              // FLS 回调
            LIST_ENTRY FlsListHead;          // FLS 列表头
            PVOID FlsBitmap;                 // FLS 位图
            ULONG FlsBitmapBits[4];          // FLS 位图位
            ULONG FlsHighIndex;              // FLS 高索引
        };

        /// NtQueryInformationProcess 函数指针类型
        typedef NTSTATUS(NTAPI* pNtQueryInformationProcess)(
            HANDLE ProcessHandle,
            ULONG ProcessInformationClass,
            PVOID ProcessInformation,
            ULONG ProcessInformationLength,
            PULONG ReturnLength
        );

        /// NtQuerySystemInformation 函数指针类型
        typedef NTSTATUS(NTAPI* pNtQuerySystemInformation)(
            ULONG SystemInformationClass,
            PVOID SystemInformation,
            ULONG SystemInformationLength,
            PULONG ReturnLength
        );

        /// 调试检测标志
        inline bool g_debugDetected = false;
    }

    /**
     * @brief 检查 PEB 的 BeingDebugged 标志
     * 
     * 通过读取 PEB 结构中的 BeingDebugged 字段判断是否被调试
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckPEB()
    {
        Detail::PEB* pPeb = (Detail::PEB*)__readgsqword(0x60);
        if (pPeb->BeingDebugged)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    /**
     * @brief 检查 NtGlobalFlag 标志
     * 
     * 当进程被调试时，NtGlobalFlag 会设置特定标志位 (0x70)
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckNtGlobalFlag()
    {
        Detail::PEB* pPeb = (Detail::PEB*)__readgsqword(0x60);
        if ((pPeb->NtGlobalFlag & 0x70) != 0)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    /**
     * @brief 检查远程调试器
     * 
     * 使用 CheckRemoteDebuggerPresent API 检测远程调试器
     * 
     * @return true 检测到远程调试器
     * @return false 未检测到远程调试器
     */
    inline bool CheckRemoteDebugger()
    {
        BOOL isDebugged = FALSE;
        auto fn = (BOOL(WINAPI*)(HANDLE, PBOOL))GetProcAddress(
            GetModuleHandleA(skCrypt("kernel32.dll")), 
            skCrypt("CheckRemoteDebuggerPresent")
        );
        if (fn)
        {
            fn(GetCurrentProcess(), &isDebugged);
            if (isDebugged)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查硬件断点
     * 
     * 通过检查调试寄存器 (DR0-DR7) 是否被设置来检测硬件断点
     * 
     * @return true 检测到硬件断点
     * @return false 未检测到硬件断点
     */
    inline bool CheckHardwareBreakpoints()
    {
        CONTEXT ctx = { 0 };
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(GetCurrentThread(), &ctx))
        {
            if (ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3 || ctx.Dr6 || ctx.Dr7)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查调试端口
     * 
     * 使用 NtQueryInformationProcess 查询 ProcessDebugPort (7)
     * 
     * @return true 检测到调试端口
     * @return false 未检测到调试端口
     */
    inline bool CheckDebugPort()
    {
        auto NtQueryInfo = (Detail::pNtQueryInformationProcess)GetProcAddress(
            GetModuleHandleA(skCrypt("ntdll.dll")), 
            skCrypt("NtQueryInformationProcess")
        );
        
        if (NtQueryInfo)
        {
            DWORD debugPort = 0;
            NTSTATUS status = NtQueryInfo(GetCurrentProcess(), 7, &debugPort, sizeof(debugPort), NULL);
            if (NT_SUCCESS(status) && debugPort != 0)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查调试对象
     * 
     * 使用 NtQueryInformationProcess 查询 ProcessDebugObjectHandle (30)
     * 
     * @return true 检测到调试对象
     * @return false 未检测到调试对象
     */
    inline bool CheckProcessDebugObject()
    {
        auto NtQueryInfo = (Detail::pNtQueryInformationProcess)GetProcAddress(
            GetModuleHandleA(skCrypt("ntdll.dll")), 
            skCrypt("NtQueryInformationProcess")
        );
        
        if (NtQueryInfo)
        {
            HANDLE debugObject = NULL;
            NTSTATUS status = NtQueryInfo(GetCurrentProcess(), 30, &debugObject, sizeof(debugObject), NULL);
            if (NT_SUCCESS(status) && debugObject != NULL)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查调试标志
     * 
     * 使用 NtQueryInformationProcess 查询 ProcessDebugFlags (31)
     * 当被调试时，该值会返回 0
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckProcessDebugFlags()
    {
        auto NtQueryInfo = (Detail::pNtQueryInformationProcess)GetProcAddress(
            GetModuleHandleA(skCrypt("ntdll.dll")), 
            skCrypt("NtQueryInformationProcess")
        );
        
        if (NtQueryInfo)
        {
            DWORD debugFlags = 1;
            NTSTATUS status = NtQueryInfo(GetCurrentProcess(), 31, &debugFlags, sizeof(debugFlags), NULL);
            if (NT_SUCCESS(status) && debugFlags == 0)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 使用 RDTSC 指令检测调试
     * 
     * 通过测量两条 RDTSC 指令之间的时钟周期差来判断
     * 如果差值过大，说明可能被单步调试
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckRDTSC()
    {
        uint64_t tsc1 = __rdtsc();
        uint64_t tsc2 = __rdtsc();
        if ((tsc2 - tsc1) > 1000)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    /**
     * @brief 通过 CloseHandle 异常检测调试
     * 
     * 当调试器存在时，关闭无效句柄会触发异常
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckCloseHandle()
    {
        HANDLE hInvalid = (HANDLE)0xDEADBEEF;
        __try
        {
            CloseHandle(hInvalid);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    /**
     * @brief 通过 OutputDebugString 检测调试
     * 
     * 当调试器存在时，OutputDebugString 会设置 GetLastError
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckOutputDebugString()
    {
        SetLastError(0);
        OutputDebugStringA(skCrypt(""));
        if (GetLastError() != 0)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    /**
     * @brief 检查父进程是否为调试器
     * 
     * 检查当前进程的父进程是否为已知的调试器进程
     * 
     * @return true 父进程是调试器
     * @return false 父进程不是调试器
     */
    inline bool CheckParentProcess()
    {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE)
            return false;

        PROCESSENTRY32 pe32 = { sizeof(PROCESSENTRY32) };
        DWORD currentPid = GetCurrentProcessId();
        DWORD parentPid = 0;

        // 查找当前进程的父进程 ID
        if (Process32First(hSnapshot, &pe32))
        {
            do
            {
                if (pe32.th32ProcessID == currentPid)
                {
                    parentPid = pe32.th32ParentProcessID;
                    break;
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);

        if (parentPid == 0)
            return false;

        // 可疑的父进程列表
        const char* suspiciousParents[] = {
            skCrypt("ollydbg.exe"),    // OllyDbg
            skCrypt("x64dbg.exe"),     // x64dbg
            skCrypt("ida.exe"),        // IDA Pro
            skCrypt("ida64.exe"),      // IDA Pro 64位
            skCrypt("windbg.exe"),     // WinDbg
            skCrypt("devenv.exe"),     // Visual Studio
            skCrypt("code.exe"),       // VS Code
            skCrypt("x32dbg.exe")      // x32dbg
        };

        // 检查父进程名称
        HANDLE hParentSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hParentSnapshot == INVALID_HANDLE_VALUE)
            return false;

        if (Process32First(hParentSnapshot, &pe32))
        {
            do
            {
                if (pe32.th32ProcessID == parentPid)
                {
                    for (const char* suspicious : suspiciousParents)
                    {
                        if (_stricmp(pe32.szExeFile, suspicious) == 0)
                        {
                            CloseHandle(hParentSnapshot);
                            Detail::g_debugDetected = true;
                            return true;
                        }
                    }
                    break;
                }
            } while (Process32Next(hParentSnapshot, &pe32));
        }
        CloseHandle(hParentSnapshot);
        return false;
    }

    /**
     * @brief 检查堆标志
     * 
     * 当进程被调试时，堆的标志会被修改
     * 
     * @return true 检测到调试器
     * @return false 未检测到调试器
     */
    inline bool CheckHeapFlags()
    {
        Detail::PEB* pPeb = (Detail::PEB*)__readgsqword(0x60);
        PVOID heap = pPeb->ProcessHeap;
        
        if (heap)
        {
            DWORD flags = *(DWORD*)((BYTE*)heap + 0x70);
            DWORD forceFlags = *(DWORD*)((BYTE*)heap + 0x74);
            
            if ((flags & ~0x40000000) || forceFlags)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 获取调试检测状态
     * 
     * @return true 已检测到调试器
     * @return false 未检测到调试器
     */
    inline bool IsDebugged()
    {
        return Detail::g_debugDetected;
    }

    /**
     * @brief 执行所有调试检测
     * 
     * 依次调用所有检测方法进行全面的调试检测
     */
    inline void RunAllChecks()
    {
        CheckPEB();
        CheckNtGlobalFlag();
        CheckRemoteDebugger();
        CheckHardwareBreakpoints();
        CheckDebugPort();
        CheckProcessDebugObject();
        CheckProcessDebugFlags();
        CheckRDTSC();
        CheckCloseHandle();
        CheckOutputDebugString();
        CheckParentProcess();
        CheckHeapFlags();
    }

    /**
     * @brief 反调试检测线程函数
     * 
     * 持续循环执行所有检测，每隔 1 秒检测一次
     */
    inline void AntiDebugThread()
    {
        while (true)
        {
            RunAllChecks();
            Sleep(1000);
        }
    }

    /**
     * @brief 启动反调试检测线程
     * 
     * 创建后台线程持续执行调试检测
     */
    inline void Start()
    {
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)AntiDebugThread, nullptr, 0, nullptr);
    }
}
