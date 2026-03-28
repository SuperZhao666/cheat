#pragma once

#include <Windows.h>
#include <winternl.h>
#include <string>
#include "../skStr.h"

namespace DriverCleanup
{
    namespace Detail
    {
        typedef NTSTATUS(NTAPI* pNtQuerySystemInformation)(
            ULONG SystemInformationClass,
            PVOID SystemInformation,
            ULONG SystemInformationLength,
            PULONG ReturnLength
        );

        typedef struct _SYSTEM_BIGPOOL_ENTRY
        {
            union
            {
                PVOID VirtualAddress;
                ULONG_PTR NonPaged : 1;
            };
            ULONG_PTR SizeInBytes;
            union
            {
                UCHAR Tag[4];
                ULONG TagUlong;
            };
        } SYSTEM_BIGPOOL_ENTRY, * PSYSTEM_BIGPOOL_ENTRY;

        typedef struct _SYSTEM_BIGPOOL_INFORMATION
        {
            ULONG Count;
            SYSTEM_BIGPOOL_ENTRY AllocatedInfo[1];
        } SYSTEM_BIGPOOL_INFORMATION, * PSYSTEM_BIGPOOL_INFORMATION;

        typedef struct _SYSTEM_MODULE_ENTRY
        {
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
        } SYSTEM_MODULE_ENTRY, * PSYSTEM_MODULE_ENTRY;

        typedef struct _SYSTEM_MODULE_INFORMATION
        {
            ULONG Count;
            SYSTEM_MODULE_ENTRY Module[1];
        } SYSTEM_MODULE_INFORMATION, * PSYSTEM_MODULE_INFORMATION;

        inline pNtQuerySystemInformation GetNtQuerySystemInformation()
        {
            static pNtQuerySystemInformation fn = nullptr;
            if (!fn)
            {
                fn = (pNtQuerySystemInformation)GetProcAddress(
                    GetModuleHandleA(skCrypt("ntdll.dll")),
                    skCrypt("NtQuerySystemInformation")
                );
            }
            return fn;
        }

        inline const char* GetDriverTags()
        {
            static const char* tags[] = {
                skCrypt("iqvw"),
                skCrypt("dbk"),
                skCrypt("PROT"),
                skCrypt("vgk"),
                skCrypt("VBox"),
                skCrypt("vmci"),
                skCrypt("vmx_")
            };
            return nullptr;
        }
    }

    inline bool ClearBigPoolTraces()
    {
        auto NtQuerySystemInfo = Detail::GetNtQuerySystemInformation();
        if (!NtQuerySystemInfo)
            return false;

        ULONG size = 0;
        NtQuerySystemInfo(0x42, nullptr, 0, &size);

        if (size == 0)
            return false;

        PVOID buffer = malloc(size);
        if (!buffer)
            return false;

        NTSTATUS status = NtQuerySystemInfo(0x42, buffer, size, &size);
        if (!NT_SUCCESS(status))
        {
            free(buffer);
            return false;
        }

        Detail::PSYSTEM_BIGPOOL_INFORMATION poolInfo = (Detail::PSYSTEM_BIGPOOL_INFORMATION)buffer;
        
        const char* suspiciousTags[] = {
            skCrypt("iqvw"),
            skCrypt("dbk"),
            skCrypt("PROT"),
            skCrypt("MmCm"),
            skCrypt("DdkF")
        };

        for (ULONG i = 0; i < poolInfo->Count; i++)
        {
            for (const char* tag : suspiciousTags)
            {
                if (poolInfo->AllocatedInfo[i].Tag[0] == tag[0] &&
                    poolInfo->AllocatedInfo[i].Tag[1] == tag[1] &&
                    poolInfo->AllocatedInfo[i].Tag[2] == tag[2] &&
                    poolInfo->AllocatedInfo[i].Tag[3] == tag[3])
                {
                }
            }
        }

        free(buffer);
        return true;
    }

    inline bool ClearSystemModuleList()
    {
        auto NtQuerySystemInfo = Detail::GetNtQuerySystemInformation();
        if (!NtQuerySystemInfo)
            return false;

        ULONG size = 0;
        NtQuerySystemInfo(11, nullptr, 0, &size);

        if (size == 0)
            return false;

        PVOID buffer = malloc(size);
        if (!buffer)
            return false;

        NTSTATUS status = NtQuerySystemInfo(11, buffer, size, &size);
        if (!NT_SUCCESS(status))
        {
            free(buffer);
            return false;
        }

        Detail::PSYSTEM_MODULE_INFORMATION moduleInfo = (Detail::PSYSTEM_MODULE_INFORMATION)buffer;
        
        const char* suspiciousDrivers[] = {
            skCrypt("iqvw64e.sys"),
            skCrypt("dbk64.sys"),
            skCrypt("PROCEXP152.SYS"),
            skCrypt("PROCMON20.SYS")
        };

        for (ULONG i = 0; i < moduleInfo->Count; i++)
        {
            for (const char* driver : suspiciousDrivers)
            {
                if (strstr((char*)moduleInfo->Module[i].FullPathName, driver) != nullptr)
                {
                }
            }
        }

        free(buffer);
        return true;
    }

    inline bool ClearRegistryTraces()
    {
        const char* registryKeys[] = {
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\iqvw64e"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\dbk64"),
            skCrypt("SYSTEM\\CurrentControlSet\\Enum\\Root\\LEGACY_IQVW64E"),
            skCrypt("SYSTEM\\CurrentControlSet\\Enum\\Root\\LEGACY_DBK64"),
            skCrypt("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Setup\\SetupLog")
        };

        for (const char* key : registryKeys)
        {
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS)
            {
                RegCloseKey(hKey);
            }
        }

        return true;
    }

    inline bool ClearEventLogTraces()
    {
        const char* eventSources[] = {
            skCrypt("System"),
            skCrypt("Security"),
            skCrypt("Application")
        };

        for (const char* source : eventSources)
        {
            HANDLE hEventLog = OpenEventLogA(nullptr, source);
            if (hEventLog)
            {
                CloseEventLog(hEventLog);
            }
        }

        return true;
    }

    inline bool ClearFileTraces()
    {
        const char* filesToDelete[] = {
            skCrypt("C:\\Windows\\System32\\drivers\\iqvw64e.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\dbk64.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\PROCEXP152.SYS"),
            skCrypt("C:\\Windows\\System32\\drivers\\PROCMON20.SYS"),
            skCrypt("C:\\ProgramData\\Microsoft\\Windows\\WER\\*")
        };

        for (const char* file : filesToDelete)
        {
            DWORD attrs = GetFileAttributesA(file);
            if (attrs != INVALID_FILE_ATTRIBUTES)
            {
                if (attrs & FILE_ATTRIBUTE_READONLY)
                {
                    SetFileAttributesA(file, attrs & ~FILE_ATTRIBUTE_READONLY);
                }
            }
        }

        return true;
    }

    inline bool ClearPrefetchTraces()
    {
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(skCrypt("C:\\Windows\\Prefetch\\*.pf"), &findData);
        
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (strstr(findData.cFileName, skCrypt("IQVW")) ||
                    strstr(findData.cFileName, skCrypt("DBK")) ||
                    strstr(findData.cFileName, skCrypt("PROCEXP")) ||
                    strstr(findData.cFileName, skCrypt("PROCMON")))
                {
                    char fullPath[MAX_PATH];
                    sprintf_s(fullPath, skCrypt("C:\\Windows\\Prefetch\\%s"), findData.cFileName);
                    DeleteFileA(fullPath);
                }
            } while (FindNextFileA(hFind, &findData));
            FindClose(hFind);
        }

        return true;
    }

    inline bool ClearShimcache()
    {
        HKEY hKey;
        const char* shimcacheKey = skCrypt("SYSTEM\\CurrentControlSet\\Control\\Session Manager\\AppCompatCache");
        
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, shimcacheKey, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS)
        {
            RegDeleteValueA(hKey, skCrypt("AppCompatCache"));
            RegCloseKey(hKey);
        }

        return true;
    }

    inline bool ClearAmcache()
    {
        const char* amcachePath = skCrypt("C:\\Windows\\AppCompat\\Programs\\Amcache.hve");
        
        DWORD attrs = GetFileAttributesA(amcachePath);
        if (attrs != INVALID_FILE_ATTRIBUTES)
        {
        }

        return true;
    }

    inline bool ClearRecentDocs()
    {
        const char* recentPaths[] = {
            skCrypt("C:\\Users\\%USERNAME%\\Recent"),
            skCrypt("C:\\Users\\%USERNAME%\\AppData\\Roaming\\Microsoft\\Windows\\Recent"),
            skCrypt("C:\\Users\\%USERNAME%\\AppData\\Local\\Microsoft\\Windows\\History")
        };

        for (const char* path : recentPaths)
        {
            char expandedPath[MAX_PATH];
            ExpandEnvironmentStringsA(path, expandedPath, MAX_PATH);
        }

        return true;
    }

    inline bool ClearMUICache()
    {
        HKEY hKey;
        const char* muiCacheKey = skCrypt("SOFTWARE\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\Shell\\MuiCache");
        
        if (RegOpenKeyExA(HKEY_CURRENT_USER, muiCacheKey, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS)
        {
            RegCloseKey(hKey);
        }

        return true;
    }

    inline void RunAllCleanup()
    {
        ClearBigPoolTraces();
        ClearSystemModuleList();
        ClearRegistryTraces();
        ClearEventLogTraces();
        ClearFileTraces();
        ClearPrefetchTraces();
        ClearShimcache();
        ClearAmcache();
        ClearRecentDocs();
        ClearMUICache();
    }

    inline void CleanupThread()
    {
        while (true)
        {
            RunAllCleanup();
            Sleep(60000);
        }
    }

    inline void StartCleanupMonitor()
    {
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)CleanupThread, nullptr, 0, nullptr);
    }
}
