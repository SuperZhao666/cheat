#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <string>
#include <vector>
#include "../skStr.h"

#pragma comment(lib, "psapi.lib")

namespace AntiAnalysis
{
    namespace Detail
    {
        inline bool g_analysisDetected = false;
        inline std::string g_detectedTool = "";

        struct WindowCheckData
        {
            const char** badWindows;
            int count;
            bool found;
            char foundWindow[256];
        };

        inline BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam)
        {
            WindowCheckData* data = (WindowCheckData*)lParam;
            char windowTitle[256];
            GetWindowTextA(hwnd, windowTitle, sizeof(windowTitle));

            for (int i = 0; i < data->count; i++)
            {
                if (strstr(windowTitle, data->badWindows[i]) != nullptr)
                {
                    data->found = true;
                    strcpy_s(data->foundWindow, windowTitle);
                    return FALSE;
                }
            }
            return TRUE;
        }
    }

    inline bool CheckAnalysisProcesses()
    {
        const char* badProcesses[] = {
            skCrypt("ollydbg.exe"),
            skCrypt("x64dbg.exe"),
            skCrypt("x32dbg.exe"),
            skCrypt("ida.exe"),
            skCrypt("ida64.exe"),
            skCrypt("idaq.exe"),
            skCrypt("idaq64.exe"),
            skCrypt("windbg.exe"),
            skCrypt("devenv.exe"),
            skCrypt("code.exe"),
            skCrypt("cheatengine-x86_64.exe"),
            skCrypt("cheatengine-i386.exe"),
            skCrypt("ce.exe"),
            skCrypt("processhacker.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("wireshark.exe"),
            skCrypt("fiddler.exe"),
            skCrypt("charles.exe"),
            skCrypt("burpsuite.exe"),
            skCrypt("reclass.exe"),
            skCrypt("reclass64.exe"),
            skCrypt("pe-bear.exe"),
            skCrypt("cff explorer.exe"),
            skCrypt("resourcehacker.exe"),
            skCrypt("pestudio.exe"),
            skCrypt("die.exe"),
            skCrypt("exeinfope.exe"),
            skCrypt("importrec.exe"),
            skCrypt("lordpe.exe"),
            skCrypt("sysinternals"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("autoruns.exe"),
            skCrypt("autoruns64.exe"),
            skCrypt("procmon.exe"),
            skCrypt("tcpview.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe"),
            skCrypt("procexp.exe"),
            skCrypt("procexp64.exe"),
            skCrypt("dnspy.exe"),
            skCrypt("dnspy64.exe"),
            skCrypt("x64dbg.exe"),
            skCrypt("x32dbg.exe"),
            skCrypt("scylla.exe"),
            skCrypt("scylla_x64.exe"),
            skCrypt("scylla_x86.exe"),
            skCrypt("idapro.exe"),
            skCrypt("idapro64.exe"),
            skCrypt("ghidra.exe"),
            skCrypt("binaryninja.exe"),
            skCrypt("radare2.exe"),
            skCrypt("r2.exe"),
            skCrypt(" Cutter.exe"),
            skCrypt("Cutter.exe"),
            skCrypt("hxd.exe"),
            skCrypt("010editor.exe"),
            skCrypt("winhex.exe"),
            skCrypt("procmon.exe"),
            skCrypt("procmon64.exe")
        };

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE)
            return false;

        PROCESSENTRY32 pe32 = { sizeof(PROCESSENTRY32) };
        bool detected = false;

        if (Process32First(hSnapshot, &pe32))
        {
            do
            {
                for (const char* badProc : badProcesses)
                {
                    if (_stricmp(pe32.szExeFile, badProc) == 0)
                    {
                        Detail::g_detectedTool = std::string(skCrypt("Analysis Process: ")) + pe32.szExeFile;
                        Detail::g_analysisDetected = true;
                        detected = true;
                        break;
                    }
                }
                if (detected) break;
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);
        return detected;
    }

    inline bool CheckAnalysisWindows()
    {
        const char* badWindows[] = {
            skCrypt("OLLYDBG"),
            skCrypt("x64dbg"),
            skCrypt("x32dbg"),
            skCrypt("IDA"),
            skCrypt("Windbg"),
            skCrypt("Cheat Engine"),
            skCrypt("Process Hacker"),
            skCrypt("Process Explorer"),
            skCrypt("Wireshark"),
            skCrypt("Fiddler"),
            skCrypt("Charles"),
            skCrypt("Burp Suite"),
            skCrypt("ReClass"),
            skCrypt("PE-bear"),
            skCrypt("CFF Explorer"),
            skCrypt("Resource Hacker"),
            skCrypt("PEStudio"),
            skCrypt("DIE"),
            skCrypt("ExeinfoPE"),
            skCrypt("dnSpy"),
            skCrypt("Ghidra"),
            skCrypt("Binary Ninja"),
            skCrypt("Cutter"),
            skCrypt("HxD"),
            skCrypt("010 Editor"),
            skCrypt("WinHex"),
            skCrypt("Scylla"),
            skCrypt("ImportRec"),
            skCrypt("LordPE")
        };

        Detail::WindowCheckData data;
        data.badWindows = badWindows;
        data.count = sizeof(badWindows) / sizeof(badWindows[0]);
        data.found = false;
        data.foundWindow[0] = '\0';

        EnumWindows(Detail::EnumWindowsProc, (LPARAM)&data);

        if (data.found)
        {
            Detail::g_detectedTool = std::string(skCrypt("Analysis Window: ")) + data.foundWindow;
            Detail::g_analysisDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckBlacklistedDrivers()
    {
        const char* badDrivers[] = {
            skCrypt("dbk64.sys"),
            skCrypt("dbk32.sys"),
            skCrypt("PROCMON20.SYS"),
            skCrypt("PROCMON22.SYS"),
            skCrypt("PROCEXP152.SYS"),
            skCrypt("sysmondrv.sys"),
            skCrypt("sand_box.sys"),
            skCrypt("sbiedrv.sys"),
            skCrypt("SbieDrv.sys"),
            skCrypt("cuckoo.sys"),
            skCrypt("vmmon.sys"),
            skCrypt("vmxnet.sys"),
            skCrypt("vmx_svga.sys"),
            skCrypt("vmci.sys"),
            skCrypt("vsepflt.sys"),
            skCrypt("vnetflt.sys")
        };

        PVOID buffer[1024];
        DWORD needed;
        if (EnumDeviceDrivers(buffer, sizeof(buffer), &needed))
        {
            int count = needed / sizeof(PVOID);
            for (int i = 0; i < count; i++)
            {
                char driverName[MAX_PATH];
                if (GetDeviceDriverBaseNameA(buffer[i], driverName, MAX_PATH))
                {
                    for (const char* badDriver : badDrivers)
                    {
                        if (_stricmp(driverName, badDriver) == 0)
                        {
                            Detail::g_detectedTool = std::string(skCrypt("Blacklisted Driver: ")) + driverName;
                            Detail::g_analysisDetected = true;
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    inline bool CheckHooks()
    {
        struct HookCheck
        {
            const char* module;
            const char* function;
        };

        HookCheck hooksToCheck[] = {
            {skCrypt("ntdll.dll"), skCrypt("NtQueryInformationProcess")},
            {skCrypt("ntdll.dll"), skCrypt("NtQuerySystemInformation")},
            {skCrypt("ntdll.dll"), skCrypt("NtReadVirtualMemory")},
            {skCrypt("ntdll.dll"), skCrypt("NtWriteVirtualMemory")},
            {skCrypt("ntdll.dll"), skCrypt("NtProtectVirtualMemory")},
            {skCrypt("kernel32.dll"), skCrypt("CreateRemoteThread")},
            {skCrypt("kernel32.dll"), skCrypt("OpenProcess")},
            {skCrypt("kernel32.dll"), skCrypt("VirtualAllocEx")},
            {skCrypt("kernel32.dll"), skCrypt("WriteProcessMemory")},
            {skCrypt("kernel32.dll"), skCrypt("ReadProcessMemory")}
        };

        for (const auto& hook : hooksToCheck)
        {
            HMODULE hModule = GetModuleHandleA(hook.module);
            if (hModule)
            {
                BYTE* funcAddr = (BYTE*)GetProcAddress(hModule, hook.function);
                if (funcAddr)
                {
                    if (funcAddr[0] == 0xE9 || 
                        (funcAddr[0] == 0xFF && funcAddr[1] == 0x25) ||
                        funcAddr[0] == 0xEB)
                    {
                        Detail::g_detectedTool = std::string("Hook detected: ") + 
                            std::string(hook.module) + "!" + std::string(hook.function);
                        Detail::g_analysisDetected = true;
                        return true;
                    }
                }
            }
        }
        return false;
    }

    inline bool CheckSandbox()
    {
        char username[256];
        DWORD size = sizeof(username);
        if (GetUserNameA(username, &size))
        {
            const char* sandboxUsers[] = {
                skCrypt("sandbox"),
                skCrypt("malware"),
                skCrypt("virus"),
                skCrypt("sample"),
                skCrypt("test"),
                skCrypt("analysis"),
                skCrypt("vmware"),
                skCrypt("vbox"),
                skCrypt("currentuser"),
                skCrypt("user")
            };

            for (const char* sandboxUser : sandboxUsers)
            {
                if (strstr(username, sandboxUser) != nullptr)
                {
                    Detail::g_detectedTool = std::string(skCrypt("Sandbox user: ")) + username;
                    Detail::g_analysisDetected = true;
                    return true;
                }
            }
        }

        char computerName[256];
        size = sizeof(computerName);
        if (GetComputerNameA(computerName, &size))
        {
            const char* sandboxComputers[] = {
                skCrypt("SANDBOX"),
                skCrypt("VIRUS"),
                skCrypt("MALWARE"),
                skCrypt("SAMPLE"),
                skCrypt("VMWARE"),
                skCrypt("VBOX"),
                skCrypt("QEMU")
            };

            for (const char* sandboxComp : sandboxComputers)
            {
                if (strstr(computerName, sandboxComp) != nullptr)
                {
                    Detail::g_detectedTool = std::string(skCrypt("Sandbox computer: ")) + computerName;
                    Detail::g_analysisDetected = true;
                    return true;
                }
            }
        }

        return false;
    }

    inline bool CheckTimingAttacks()
    {
        DWORD startTime = GetTickCount();
        Sleep(500);
        DWORD endTime = GetTickCount();
        
        if ((endTime - startTime) < 400)
        {
            Detail::g_detectedTool = skCrypt("Timing acceleration detected");
            Detail::g_analysisDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckDebugPrivileges()
    {
        BOOL debugPriv = FALSE;
        HANDLE hToken;
        
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
        {
            LUID luid;
            if (LookupPrivilegeValueA(NULL, SE_DEBUG_NAME, &luid))
            {
                PRIVILEGE_SET ps = { 1, 0, {{luid, 0}} };
                PrivilegeCheck(hToken, &ps, &debugPriv);
            }
            CloseHandle(hToken);
        }

        if (debugPriv)
        {
            Detail::g_detectedTool = skCrypt("Debug privileges detected");
            Detail::g_analysisDetected = true;
            return true;
        }
        return false;
    }

    inline bool CheckLoadedModules()
    {
        HMODULE hModules[1024];
        DWORD cbNeeded;
        
        if (EnumProcessModules(GetCurrentProcess(), hModules, sizeof(hModules), &cbNeeded))
        {
            int count = cbNeeded / sizeof(HMODULE);
            
            const char* badModules[] = {
                skCrypt("symsrv.dll"),
                skCrypt("dbgcore.dll"),
                skCrypt("dbghelp.dll"),
                skCrypt("api-ms-win-core-debug-l1-1-0.dll"),
                skCrypt("api-ms-win-core-debug-l1-1-1.dll")
            };

            for (int i = 0; i < count; i++)
            {
                char moduleName[MAX_PATH];
                if (GetModuleFileNameExA(GetCurrentProcess(), hModules[i], moduleName, MAX_PATH))
                {
                    for (const char* badMod : badModules)
                    {
                        if (strstr(moduleName, badMod) != nullptr)
                        {
                            Detail::g_detectedTool = std::string(skCrypt("Bad module: ")) + moduleName;
                            Detail::g_analysisDetected = true;
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    inline bool IsAnalysisDetected()
    {
        return Detail::g_analysisDetected;
    }

    inline std::string GetDetectedTool()
    {
        return Detail::g_detectedTool;
    }

    inline void RunAllChecks()
    {
        CheckAnalysisProcesses();
        CheckAnalysisWindows();
        CheckBlacklistedDrivers();
        CheckHooks();
        CheckSandbox();
        CheckTimingAttacks();
        // TEMPORARILY DISABLED: Debug privileges check (fails when run as admin)
        // CheckDebugPrivileges();
        CheckLoadedModules();
    }

    inline bool IsUnderAnalysis()
    {
        RunAllChecks();
        return Detail::g_analysisDetected;
    }
}
