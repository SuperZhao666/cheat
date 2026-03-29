/**
 * @file AntiDebug.hpp
 * @brief Anti-debug detection module
 */
#pragma once

#include <Windows.h>
#include <intrin.h>
#include <TlHelp32.h>
#include "../skStr.h"

#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#ifndef NTAPI
#define NTAPI __stdcall
#endif

namespace AntiDebug
{
    namespace Detail
    {
        inline bool g_debugDetected = false;

        typedef NTSTATUS(NTAPI* pNtQueryInformationProcess)(
            HANDLE ProcessHandle,
            ULONG ProcessInformationClass,
            PVOID ProcessInformation,
            ULONG ProcessInformationLength,
            PULONG ReturnLength
        );
    }

    inline bool CheckPEB()
    {
        BYTE beingDebugged = 0;
        BYTE* pPeb = (BYTE*)__readgsqword(0x60);
        beingDebugged = *(pPeb + 2);
        if (beingDebugged)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckNtGlobalFlag()
    {
        BYTE* pPeb = (BYTE*)__readgsqword(0x60);
        ULONG ntGlobalFlag = *(ULONG*)(pPeb + 0xBC);
        if ((ntGlobalFlag & 0x70) != 0)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckRemoteDebugger()
    {
        BOOL isDebugged = FALSE;
        CheckRemoteDebuggerPresent(GetCurrentProcess(), &isDebugged);
        if (isDebugged)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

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
            if (status >= 0 && debugPort != 0)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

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
            if (status >= 0 && debugObject != NULL)
            {
                Detail::g_debugDetected = true;
                return true;
            }
        }
        return false;
    }

    inline bool CheckRDTSC()
    {
        unsigned __int64 tsc1 = __rdtsc();
        unsigned __int64 tsc2 = __rdtsc();
        if ((tsc2 - tsc1) > 1000)
        {
            Detail::g_debugDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckParentProcess()
    {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE)
            return false;

        PROCESSENTRY32 pe32 = { sizeof(PROCESSENTRY32) };
        DWORD currentPid = GetCurrentProcessId();
        DWORD parentPid = 0;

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

        const char* suspiciousParents[] = {
            "ollydbg.exe", "x64dbg.exe", "ida.exe", "ida64.exe",
            "windbg.exe", "devenv.exe", "code.exe", "x32dbg.exe"
        };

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

    inline bool IsDebugged()
    {
        return Detail::g_debugDetected;
    }

    inline void RunAllChecks()
    {
        CheckPEB();
        CheckNtGlobalFlag();
        CheckRemoteDebugger();
        CheckHardwareBreakpoints();
        CheckDebugPort();
        CheckProcessDebugObject();
        CheckRDTSC();
        CheckParentProcess();
    }

    inline void Start()
    {
        RunAllChecks();
    }
}
