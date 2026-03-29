#include <Windows.h>
#include <ntstatus.h>
#include <TlHelp32.h>
#include <string>
#include <iostream>
#include <tchar.h>
#include <thread>
#include "xor.h"
#include "Protection/AntiDebug.hpp"
#include "Protection/AntiVM.hpp"

#define GetPID GetWindowThreadProcessId
extern "C" NTSTATUS NTAPI RtlAdjustPrivilege(ULONG Privilege, BOOLEAN Enable, BOOLEAN CurrentThread, PBOOLEAN OldValue);
extern "C" NTSTATUS NTAPI NtRaiseHardError(LONG ErrorStatus, ULONG NumberOfParameters, ULONG UnicodeStringParameterMask,
	PULONG_PTR Parameters, ULONG ValidResponseOptions, PULONG Response);


bool IsProcessRunning(const TCHAR* const executableName) {
	PROCESSENTRY32 entry;
	entry.dwSize = sizeof(PROCESSENTRY32);

	const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);

	if (!Process32First(snapshot, &entry)) {
		CloseHandle(snapshot);
		return false;
	}

	do {
		if (!_tcsicmp(entry.szExeFile, executableName)) {
			CloseHandle(snapshot);
			return true;
		}
	} while (Process32Next(snapshot, &entry));

	CloseHandle(snapshot);
	return false;
}

inline void SpyPrograms()
{
    const char* spyProcesses[] = {
        E("ollydbg.exe"),
        E("x64dbg.exe"),
        E("x32dbg.exe"),
        E("ida.exe"),
        E("ida64.exe"),
        E("idaq.exe"),
        E("idaq64.exe"),
        E("windbg.exe"),
        E("devenv.exe"),
        E("cheatengine-x86_64.exe"),
        E("cheatengine-i386.exe"),
        E("processhacker.exe"),
        E("procmon.exe"),
        E("procmon64.exe"),
        E("procexp.exe"),
        E("procexp64.exe"),
        E("wireshark.exe"),
        E("fiddler.exe"),
        E("httpdebugger.exe"),
        E("httpdebuggerpro.exe"),
        E("burpsuite.exe"),
        E("dnspy.exe"),
        E("dnspy-x86.exe"),
        E("x64dbg.exe"),
        E("scylla.exe"),
        E("scylla_x64.exe"),
        E("scylla_x86.exe"),
        E("pestudio.exe"),
        E("lordpe.exe"),
        E("importrec.exe"),
        E("resourcehacker.exe"),
        E("reshacker.exe"),
        E("peid.exe"),
        E("die.exe"),
        E("exeinfope.exe")
    };

    while (true)
    {
        for (const char* proc : spyProcesses)
        {
            if (IsProcessRunning(_T(proc)))
            {
                std::cout << E("[Security] Detected suspicious process: ") << proc << std::endl;
                system("pause");
                ExitProcess(0);
            }
        }
        Sleep(3000);
    }
}

inline void findwind()
{
    const char* windowTitles[] = {
        "OllyDbg",
        "x64dbg",
        "x32dbg",
        "IDA",
        "IDA Pro",
        "WinDbg",
        "Cheat Engine",
        "Process Hacker",
        "Process Monitor",
        "Process Explorer",
        "Wireshark",
        "Fiddler",
        "HTTP Debugger",
        "Burp Suite",
        "dnSpy",
        "Scylla",
        "PE-bear",
        "CFF Explorer",
        "Resource Hacker"
    };

    while (true)
    {
        for (const char* title : windowTitles)
        {
            HWND hwnd = FindWindowA(NULL, title);
            if (hwnd != NULL)
            {
                std::cout << "[Security] DETECTED suspicious window: " << title << std::endl;
                system("pause");
                ExitProcess(0);
            }
        }
        Sleep(3000);
    }
}

inline void vmdedect()
{
    while (true)
    {
        if (AntiVM::IsRunningInVM())
        {
            std::cout << E("[Security] Virtual machine detected: ") << AntiVM::GetDetectedVM() << std::endl;
            system("pause");
            ExitProcess(0);
        }
        Sleep(5000);
    }
}

inline void driverdetect()
{
    const char* suspiciousDrivers[] = {
        E("dbk64.sys"),
        E("dbk32.sys"),
        E("PROCEXP64.sys"),
        E("PROCEXP.sys"),
        E("PROCMON64.sys"),
        E("PROCMON.sys"),
        E("sysmon64.sys"),
        E("sysmon.sys")
    };

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        PROCESSENTRY32 pe32 = { sizeof(PROCESSENTRY32) };
        if (Process32First(hSnapshot, &pe32))
        {
            do
            {
                for (const char* driver : suspiciousDrivers)
                {
                    if (_stricmp(pe32.szExeFile, driver) == 0)
                    {
                        std::cout << E("[Security] Detected suspicious driver: ") << driver << std::endl;
                        system("pause");
                        CloseHandle(hSnapshot);
                        ExitProcess(0);
                    }
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);
    }
}

inline void DebugControl()
{
    if (AntiDebug::CheckPEB())
    {
        std::cout << E("[Security] Debugger detected via PEB") << std::endl;
        system("pause");
        ExitProcess(0);
    }
    
    if (AntiDebug::CheckRemoteDebugger())
    {
        std::cout << E("[Security] Remote debugger detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
    
    if (AntiDebug::CheckHardwareBreakpoints())
    {
        std::cout << E("[Security] Hardware breakpoints detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
}

inline void DebugControl2()
{
    if (AntiDebug::CheckDebugPort())
    {
        std::cout << E("[Security] Debug port detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
    
    if (AntiDebug::CheckProcessDebugObject())
    {
        std::cout << E("[Security] Debug object detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
    
    if (AntiDebug::CheckRDTSC())
    {
        std::cout << E("[Security] RDTSC anomaly detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
    
    if (AntiDebug::CheckParentProcess())
    {
        std::cout << E("[Security] Suspicious parent process detected") << std::endl;
        system("pause");
        ExitProcess(0);
    }
}


