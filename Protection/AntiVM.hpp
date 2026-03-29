#pragma once

#include <Windows.h>
#include <intrin.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <Iphlpapi.h>
#include <iostream>
#include "../skStr.h"

#pragma comment(lib, "iphlpapi.lib")

namespace AntiVM
{
    namespace Detail
    {
        inline bool g_vmDetected = false;
        inline std::string g_detectedVM = "";
    }

    inline bool CheckVMProcesses()
    {
        std::cout << "[AntiVM] Checking VM processes..." << std::endl;
        const char* vmProcesses[] = {
            skCrypt("vmtoolsd.exe"),
            skCrypt("vmwaretray.exe"),
            skCrypt("vmwareuser.exe"),
            skCrypt("VGAuthService.exe"),
            skCrypt("vmacthlp.exe"),
            skCrypt("VBoxService.exe"),
            skCrypt("VBoxTray.exe"),
            skCrypt("xenservice.exe"),
            skCrypt("qemu-ga.exe"),
            skCrypt("prl_tools.exe"),
            skCrypt("prl_cc.exe"),
            skCrypt("SharedIntApp.exe"),
            skCrypt("VMSrvc.exe"),
            skCrypt("Procmon.exe")
        };

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE)
        {
            std::cout << "[AntiVM] Failed to create process snapshot" << std::endl;
            return false;
        }

        PROCESSENTRY32 pe32 = { sizeof(PROCESSENTRY32) };
        bool detected = false;

        if (Process32First(hSnapshot, &pe32))
        {
            do
            {
                for (const char* vmProc : vmProcesses)
                {
                    if (_stricmp(pe32.szExeFile, vmProc) == 0)
                    {
                        std::cout << "[AntiVM] DETECTED VM Process: " << pe32.szExeFile << std::endl;
                        Detail::g_detectedVM = std::string(skCrypt("VM Process: ")) + pe32.szExeFile;
                        Detail::g_vmDetected = true;
                        detected = true;
                        break;
                    }
                }
                if (detected) break;
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);
        if (!detected) std::cout << "[AntiVM] No VM processes found" << std::endl;
        return detected;
    }

    inline bool CheckVMRegistry()
    {
        std::cout << "[AntiVM] Checking VM registry keys..." << std::endl;
        HKEY hKey;
        const char* vmKeys[] = {
            skCrypt("HARDWARE\\ACPI\\DSDT\\VBOX__"),
            skCrypt("HARDWARE\\ACPI\\FADT\\VBOX__"),
            skCrypt("HARDWARE\\ACPI\\RSDT\\VBOX__"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxGuest"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxMouse"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxSF"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxVideo"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmhgfs"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VMMEMCTL"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmrawdsk"),
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmusbmouse"),
            skCrypt("SOFTWARE\\VMware, Inc.\\VMware Tools"),
            skCrypt("SOFTWARE\\Oracle\\VirtualBox Guest Additions"),
            skCrypt("SOFTWARE\\Wine"),
            skCrypt("SOFTWARE\\Microsoft\\Virtual Machine\\Guest\\Parameters")
        };

        for (const char* key : vmKeys)
        {
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
            {
                RegCloseKey(hKey);
                std::cout << "[AntiVM] DETECTED VM Registry: " << key << std::endl;
                Detail::g_detectedVM = std::string(skCrypt("VM Registry: ")) + key;
                Detail::g_vmDetected = true;
                return true;
            }
        }
        std::cout << "[AntiVM] No VM registry keys found" << std::endl;
        return false;
    }

    inline bool CheckCPUID()
    {
        std::cout << "[AntiVM] Checking CPUID..." << std::endl;
        int cpuInfo[4];
        
        __cpuid(cpuInfo, 1);
        bool hypervisorBit = (cpuInfo[2] >> 31) & 1;
        std::cout << "[AntiVM] CPUID Hypervisor bit: " << (hypervisorBit ? "SET (VM detected)" : "NOT set (physical machine)") << std::endl;

        __cpuid(cpuInfo, 0x40000000);
        char vendor[13];
        memcpy(vendor, &cpuInfo[1], 4);
        memcpy(vendor + 4, &cpuInfo[2], 4);
        memcpy(vendor + 8, &cpuInfo[3], 4);
        vendor[12] = '\0';

        std::cout << "[AntiVM] CPUID Hypervisor Vendor: \"" << vendor << "\"" << std::endl;

        struct VMInfo {
            const char* vendorPattern;
            const char* name;
        };

        VMInfo vmList[] = {
            {"VMwareVMware", "VMware Workstation/ESXi"},
            {"Microsoft Hv", "Microsoft Hyper-V"},
            {"KVMKVMKVM", "KVM/QEMU"},
            {"XenVMMXenVMM", "Xen"},
            {"prl hyperv", "Parallels"},
            {"VBoxVBoxVBox", "Oracle VirtualBox"},
            {"QEMUVBOX", "QEMU"}
        };

        for (int i = 0; i < 7; i++)
        {
            if (strstr(vendor, vmList[i].vendorPattern) != nullptr)
            {
                std::cout << "[AntiVM] DETECTED VM Type: " << vmList[i].name << std::endl;
                Detail::g_detectedVM = std::string("VM Type: ") + vmList[i].name + " (Vendor: " + vendor + ")";
                Detail::g_vmDetected = true;
                return true;
            }
        }

        if (hypervisorBit)
        {
            std::cout << "[AntiVM] DETECTED Hypervisor bit set but vendor unknown: " << vendor << std::endl;
            Detail::g_detectedVM = std::string("Unknown Hypervisor (Vendor: ") + vendor + ")";
            Detail::g_vmDetected = true;
            return true;
        }

        std::cout << "[AntiVM] CPUID check passed - No hypervisor detected" << std::endl;
        return false;
    }

    inline bool CheckVMDrivers()
    {
        std::cout << "[AntiVM] Checking VM driver modules..." << std::endl;
        const char* vmDrivers[] = {
            skCrypt("VBoxGuest"),
            skCrypt("VBoxMouse"),
            skCrypt("VBoxSF"),
            skCrypt("VBoxVideo"),
            skCrypt("vmhgfs"),
            skCrypt("vmmemctl"),
            skCrypt("vmrawdsk"),
            skCrypt("vmusbmouse"),
            skCrypt("vmx_svga"),
            skCrypt("vmxnet"),
            skCrypt("vmxnet3"),
            skCrypt("vmci"),
            skCrypt("vsepflt"),
            skCrypt("vnetflt"),
            skCrypt("vmdebug")
        };

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
        if (hSnapshot == INVALID_HANDLE_VALUE)
        {
            std::cout << "[AntiVM] Failed to create module snapshot" << std::endl;
            return false;
        }

        MODULEENTRY32 me32 = { sizeof(MODULEENTRY32) };
        bool detected = false;

        if (Module32First(hSnapshot, &me32))
        {
            do
            {
                for (const char* vmDriver : vmDrivers)
                {
                    if (_stricmp(me32.szModule, vmDriver) == 0)
                    {
                        std::cout << "[AntiVM] DETECTED VM Driver: " << me32.szModule << std::endl;
                        Detail::g_detectedVM = std::string(skCrypt("VM Driver: ")) + me32.szModule;
                        Detail::g_vmDetected = true;
                        detected = true;
                        break;
                    }
                }
                if (detected) break;
            } while (Module32Next(hSnapshot, &me32));
        }
        CloseHandle(hSnapshot);
        if (!detected) std::cout << "[AntiVM] No VM driver modules found" << std::endl;
        return detected;
    }

    inline bool CheckVMMacAddress()
    {
        std::cout << "[AntiVM] Checking MAC addresses..." << std::endl;
        DWORD dwSize = 0;
        if (GetAdaptersInfo(nullptr, &dwSize) != ERROR_BUFFER_OVERFLOW)
        {
            std::cout << "[AntiVM] No network adapters found" << std::endl;
            return false;
        }

        std::vector<BYTE> buffer(dwSize);
        PIP_ADAPTER_INFO pAdapterInfo = (PIP_ADAPTER_INFO)buffer.data();
        
        if (GetAdaptersInfo(pAdapterInfo, &dwSize) != ERROR_SUCCESS)
        {
            std::cout << "[AntiVM] Failed to get adapter info" << std::endl;
            return false;
        }

        PIP_ADAPTER_INFO pAdapter = pAdapterInfo;
        while (pAdapter)
        {
            BYTE mac[6];
            memcpy(mac, pAdapter->Address, 6);

            if ((mac[0] == 0x00 && mac[1] == 0x0C && mac[2] == 0x29) ||
                (mac[0] == 0x00 && mac[1] == 0x50 && mac[2] == 0x56) ||
                (mac[0] == 0x00 && mac[1] == 0x05 && mac[2] == 0x69) ||
                (mac[0] == 0x08 && mac[1] == 0x00 && mac[2] == 0x27) ||
                (mac[0] == 0x00 && mac[1] == 0x15 && mac[2] == 0x5D) ||
                (mac[0] == 0x00 && mac[1] == 0x1C && mac[2] == 0x42) ||
                (mac[0] == 0x52 && mac[1] == 0x54 && mac[2] == 0x00))
            {
                std::cout << "[AntiVM] DETECTED VM MAC Address" << std::endl;
                Detail::g_detectedVM = skCrypt("VM MAC Address detected");
                Detail::g_vmDetected = true;
                return true;
            }
            pAdapter = pAdapter->Next;
        }
        std::cout << "[AntiVM] No VM MAC addresses found" << std::endl;
        return false;
    }

    inline bool CheckVMDiskSize()
    {
        std::cout << "[AntiVM] Checking disk size..." << std::endl;
        ULARGE_INTEGER freeBytesAvailable, totalNumberOfBytes, totalNumberOfFreeBytes;
        
        if (GetDiskFreeSpaceExA(skCrypt("C:\\"), &freeBytesAvailable, &totalNumberOfBytes, &totalNumberOfFreeBytes))
        {
            ULONGLONG totalGB = totalNumberOfBytes.QuadPart / (1024 * 1024 * 1024);
            std::cout << "[AntiVM] Disk size: " << totalGB << " GB" << std::endl;
            if (totalGB < 60)
            {
                std::cout << "[AntiVM] DETECTED Small disk (likely VM)" << std::endl;
                Detail::g_detectedVM = skCrypt("Small disk size (likely VM)");
                Detail::g_vmDetected = true;
                return true;
            }
        }
        std::cout << "[AntiVM] Disk size check passed" << std::endl;
        return false;
    }

    inline bool CheckVMFiles()
    {
        std::cout << "[AntiVM] Checking VM driver files..." << std::endl;
        const char* vmFiles[] = {
            skCrypt("C:\\Windows\\System32\\drivers\\vmmouse.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\vmhgfs.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxMouse.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxGuest.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxSF.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxVideo.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\vmsrvc.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\vpc-s3.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\vpcusb.sys"),
            skCrypt("C:\\Windows\\System32\\drivers\\vmci.sys")
        };

        for (const char* file : vmFiles)
        {
            DWORD attr = GetFileAttributesA(file);
            if (attr != INVALID_FILE_ATTRIBUTES)
            {
                std::cout << "[AntiVM] DETECTED VM File exists: " << file << std::endl;
                Detail::g_detectedVM = std::string(skCrypt("VM File: ")) + file;
                Detail::g_vmDetected = true;
                return true;
            }
        }
        std::cout << "[AntiVM] No VM driver files found" << std::endl;
        return false;
    }

    inline bool CheckWine()
    {
        std::cout << "[AntiVM] Checking for Wine..." << std::endl;
        HMODULE hNtDll = GetModuleHandleA(skCrypt("ntdll.dll"));
        if (hNtDll)
        {
            if (GetProcAddress(hNtDll, skCrypt("wine_get_version")))
            {
                std::cout << "[AntiVM] DETECTED Wine" << std::endl;
                Detail::g_detectedVM = skCrypt("Wine detected");
                Detail::g_vmDetected = true;
                return true;
            }
        }
        std::cout << "[AntiVM] Wine not detected" << std::endl;
        return false;
    }

    inline bool CheckSystemManufacturer()
    {
        std::cout << "[AntiVM] Checking system manufacturer..." << std::endl;
        HKEY hKey;
        char manufacturer[256] = { 0 };
        DWORD size = sizeof(manufacturer);
        
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, 
            skCrypt("HARDWARE\\DESCRIPTION\\System\\BIOS"), 
            0, KEY_READ, &hKey) == ERROR_SUCCESS)
        {
            if (RegQueryValueExA(hKey, skCrypt("SystemManufacturer"), 
                nullptr, nullptr, (LPBYTE)manufacturer, &size) == ERROR_SUCCESS)
            {
                const char* vmManufacturers[] = {
                    skCrypt("VMware"),
                    skCrypt("innotek"),
                    skCrypt("Xen"),
                    skCrypt("Microsoft Corporation"),
                    skCrypt("Parallels"),
                    skCrypt("QEMU")
                };

                for (const char* vmMfr : vmManufacturers)
                {
                    if (strstr(manufacturer, vmMfr) != nullptr)
                    {
                        RegCloseKey(hKey);
                        std::cout << "[AntiVM] DETECTED VM Manufacturer: " << manufacturer << std::endl;
                        Detail::g_detectedVM = std::string(skCrypt("VM Manufacturer: ")) + manufacturer;
                        Detail::g_vmDetected = true;
                        return true;
                    }
                }
            }
            RegCloseKey(hKey);
        }
        std::cout << "[AntiVM] No VM manufacturer detected" << std::endl;
        return false;
    }

    inline bool IsVMDetected()
    {
        return Detail::g_vmDetected;
    }

    inline std::string GetDetectedVM()
    {
        return Detail::g_detectedVM;
    }

    inline void RunAllChecks()
    {
        CheckVMProcesses();
        CheckVMRegistry();
        CheckCPUID();
        CheckVMDrivers();
        CheckVMMacAddress();
        CheckVMDiskSize();
        CheckVMFiles();
        CheckWine();
        CheckSystemManufacturer();
    }

    inline bool IsRunningInVM()
    {
        std::cout << "[AntiVM] Starting VM detection checks..." << std::endl;
        
        std::cout << "[AntiVM] Check 1: VM Processes..." << std::endl;
        if (CheckVMProcesses()) { std::cout << "[AntiVM] RESULT: VM detected by processes!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 2: VM Registry..." << std::endl;
        if (CheckVMRegistry()) { std::cout << "[AntiVM] RESULT: VM detected by registry!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 3: CPUID..." << std::endl;
        if (CheckCPUID()) { std::cout << "[AntiVM] RESULT: VM detected by CPUID!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 4: VM Drivers..." << std::endl;
        if (CheckVMDrivers()) { std::cout << "[AntiVM] RESULT: VM detected by drivers!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 5: VM MAC Address..." << std::endl;
        if (CheckVMMacAddress()) { std::cout << "[AntiVM] RESULT: VM detected by MAC!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 6: VM Disk Size..." << std::endl;
        if (CheckVMDiskSize()) { std::cout << "[AntiVM] RESULT: VM detected by disk size!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 7: VM Files..." << std::endl;
        if (CheckVMFiles()) { std::cout << "[AntiVM] RESULT: VM detected by files!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 8: Wine..." << std::endl;
        if (CheckWine()) { std::cout << "[AntiVM] RESULT: Wine detected!" << std::endl; return true; }
        
        std::cout << "[AntiVM] Check 9: System Manufacturer..." << std::endl;
        if (CheckSystemManufacturer()) { std::cout << "[AntiVM] RESULT: VM detected by manufacturer!" << std::endl; return true; }
        
        std::cout << "[AntiVM] All checks passed - NOT running in VM" << std::endl;
        return Detail::g_vmDetected;
    }
}
