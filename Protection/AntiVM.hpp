/**
 * @file AntiVM.hpp
 * @brief 反虚拟机检测模块
 * 
 * 提供多种虚拟机检测方法，用于检测程序是否运行在虚拟环境中。
 * 包括 CPUID 检测、注册表检测、进程检测、MAC 地址检测等技术。
 */
#pragma once

#include <Windows.h>
#include <intrin.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <Iphlpapi.h>
#include "../skStr.h"

#pragma comment(lib, "iphlpapi.lib")

namespace AntiVM
{
    namespace Detail
    {
        /// 虚拟机检测标志
        inline bool g_vmDetected = false;
        /// 检测到的虚拟机信息
        inline std::string g_detectedVM = "";
    }

    /**
     * @brief 检查虚拟机进程
     * 
     * 扫描系统中是否存在已知的虚拟机相关进程
     * 
     * @return true 检测到虚拟机进程
     * @return false 未检测到虚拟机进程
     */
    inline bool CheckVMProcesses()
    {
        // 已知的虚拟机进程列表
        const char* vmProcesses[] = {
            skCrypt("vmtoolsd.exe"),      // VMware Tools 服务
            skCrypt("vmwaretray.exe"),    // VMware 托盘程序
            skCrypt("vmwareuser.exe"),    // VMware 用户进程
            skCrypt("VGAuthService.exe"), // VMware VGAuth 服务
            skCrypt("vmacthlp.exe"),      // VMware 激活助手
            skCrypt("VBoxService.exe"),   // VirtualBox 服务
            skCrypt("VBoxTray.exe"),      // VirtualBox 托盘程序
            skCrypt("xenservice.exe"),    // Xen 服务
            skCrypt("qemu-ga.exe"),       // QEMU 来宾代理
            skCrypt("prl_tools.exe"),     // Parallels Tools
            skCrypt("prl_cc.exe"),        // Parallels 控制中心
            skCrypt("SharedIntApp.exe"),  // 共享应用程序
            skCrypt("VMSrvc.exe"),        // VM 服务
            skCrypt("Procmon.exe")        // Process Monitor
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
                for (const char* vmProc : vmProcesses)
                {
                    if (_stricmp(pe32.szExeFile, vmProc) == 0)
                    {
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
        return detected;
    }

    /**
     * @brief 检查虚拟机注册表键
     * 
     * 检查注册表中是否存在虚拟机相关的键值
     * 
     * @return true 检测到虚拟机注册表键
     * @return false 未检测到虚拟机注册表键
     */
    inline bool CheckVMRegistry()
    {
        HKEY hKey;
        // 已知的虚拟机注册表键列表
        const char* vmKeys[] = {
            skCrypt("HARDWARE\\ACPI\\DSDT\\VBOX__"),                    // VirtualBox DSDT
            skCrypt("HARDWARE\\ACPI\\FADT\\VBOX__"),                    // VirtualBox FADT
            skCrypt("HARDWARE\\ACPI\\RSDT\\VBOX__"),                    // VirtualBox RSDT
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxGuest"),  // VirtualBox 来宾驱动
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxMouse"),  // VirtualBox 鼠标驱动
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxSF"),     // VirtualBox 共享文件夹
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VBoxVideo"),  // VirtualBox 视频驱动
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmhgfs"),     // VMware 共享文件夹
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\VMMEMCTL"),   // VMware 内存控制
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmrawdsk"),   // VMware 原始磁盘
            skCrypt("SYSTEM\\CurrentControlSet\\Services\\vmusbmouse"), // VMware USB 鼠标
            skCrypt("SOFTWARE\\VMware, Inc.\\VMware Tools"),            // VMware Tools
            skCrypt("SOFTWARE\\Oracle\\VirtualBox Guest Additions"),    // VirtualBox 增强功能
            skCrypt("SOFTWARE\\Wine"),                                   // Wine 兼容层
            skCrypt("SOFTWARE\\Microsoft\\Virtual Machine\\Guest\\Parameters")  // Hyper-V 参数
        };

        for (const char* key : vmKeys)
        {
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
            {
                RegCloseKey(hKey);
                Detail::g_detectedVM = std::string(skCrypt("VM Registry: ")) + key;
                Detail::g_vmDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 使用 CPUID 指令检测虚拟机
     * 
     * 通过 CPUID 指令检测虚拟机特征：
     * 1. 检查 Hypervisor 位 (ECX 第 31 位)
     * 2. 检查 CPU 供应商字符串
     * 
     * @return true 检测到虚拟机
     * @return false 未检测到虚拟机
     */
    inline bool CheckCPUID()
    {
        int cpuInfo[4];
        
        // 检查 Hypervisor 存在位 (功能号 1, ECX 第 31 位)
        __cpuid(cpuInfo, 1);
        if ((cpuInfo[2] >> 31) & 1)
        {
            Detail::g_detectedVM = skCrypt("CPUID Hypervisor bit set");
            Detail::g_vmDetected = true;
            return true;
        }

        // 获取虚拟机供应商字符串 (功能号 0x40000000)
        __cpuid(cpuInfo, 0x40000000);
        char vendor[13];
        memcpy(vendor, &cpuInfo[1], 4);
        memcpy(vendor + 4, &cpuInfo[2], 4);
        memcpy(vendor + 8, &cpuInfo[3], 4);
        vendor[12] = '\0';

        // 已知的虚拟机供应商字符串
        const char* vmVendors[] = {
            skCrypt("VMwareVMware"),    // VMware
            skCrypt("Microsoft Hv"),    // Hyper-V
            skCrypt("KVMKVMKVM"),       // KVM
            skCrypt("XenVMMXenVMM"),    // Xen
            skCrypt("prl hyperv"),      // Parallels
            skCrypt("VBoxVBoxVBox"),    // VirtualBox
            skCrypt("QEMUVBOX")         // QEMU
        };

        for (const char* vmVendor : vmVendors)
        {
            if (strstr(vendor, vmVendor) != nullptr)
            {
                Detail::g_detectedVM = std::string(skCrypt("CPUID Vendor: ")) + vendor;
                Detail::g_vmDetected = true;
                return true;
            }
        }

        return false;
    }

    /**
     * @brief 检查虚拟机驱动模块
     * 
     * 扫描当前进程加载的模块中是否存在虚拟机驱动
     * 
     * @return true 检测到虚拟机驱动
     * @return false 未检测到虚拟机驱动
     */
    inline bool CheckVMDrivers()
    {
        // 已知的虚拟机驱动列表
        const char* vmDrivers[] = {
            skCrypt("VBoxGuest"),      // VirtualBox 来宾驱动
            skCrypt("VBoxMouse"),      // VirtualBox 鼠标驱动
            skCrypt("VBoxSF"),         // VirtualBox 共享文件夹
            skCrypt("VBoxVideo"),      // VirtualBox 视频驱动
            skCrypt("vmhgfs"),         // VMware 共享文件夹
            skCrypt("vmmemctl"),       // VMware 内存控制
            skCrypt("vmrawdsk"),       // VMware 原始磁盘
            skCrypt("vmusbmouse"),     // VMware USB 鼠标
            skCrypt("vmx_svga"),       // VMware SVGA 驱动
            skCrypt("vmxnet"),         // VMware 网络驱动
            skCrypt("vmxnet3"),        // VMware 网络驱动 v3
            skCrypt("vmci"),           // VMware CI 驱动
            skCrypt("vsepflt"),        // VMware EP 过滤器
            skCrypt("vnetflt"),        // VMware 网络过滤器
            skCrypt("vmdebug")         // VMware 调试驱动
        };

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
        if (hSnapshot == INVALID_HANDLE_VALUE)
            return false;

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
        return detected;
    }

    /**
     * @brief 检查虚拟机 MAC 地址
     * 
     * 检查网络适配器的 MAC 地址是否属于已知的虚拟机厂商
     * 
     * VMware: 00:0C:29, 00:50:56, 00:05:69
     * VirtualBox: 08:00:27
     * Hyper-V: 00:15:5D
     * Parallels: 00:1C:42
     * QEMU: 52:54:00
     * 
     * @return true 检测到虚拟机 MAC 地址
     * @return false 未检测到虚拟机 MAC 地址
     */
    inline bool CheckVMMacAddress()
    {
        DWORD dwSize = 0;
        if (GetAdaptersInfo(nullptr, &dwSize) != ERROR_BUFFER_OVERFLOW)
            return false;

        std::vector<BYTE> buffer(dwSize);
        PIP_ADAPTER_INFO pAdapterInfo = (PIP_ADAPTER_INFO)buffer.data();
        
        if (GetAdaptersInfo(pAdapterInfo, &dwSize) != ERROR_SUCCESS)
            return false;

        PIP_ADAPTER_INFO pAdapter = pAdapterInfo;
        while (pAdapter)
        {
            BYTE mac[6];
            memcpy(mac, pAdapter->Address, 6);

            // 检查已知的虚拟机 MAC 地址前缀
            if ((mac[0] == 0x00 && mac[1] == 0x0C && mac[2] == 0x29) ||  // VMware
                (mac[0] == 0x00 && mac[1] == 0x50 && mac[2] == 0x56) ||  // VMware
                (mac[0] == 0x00 && mac[1] == 0x05 && mac[2] == 0x69) ||  // VMware
                (mac[0] == 0x08 && mac[1] == 0x00 && mac[2] == 0x27) ||  // VirtualBox
                (mac[0] == 0x00 && mac[1] == 0x15 && mac[2] == 0x5D) ||  // Hyper-V
                (mac[0] == 0x00 && mac[1] == 0x1C && mac[2] == 0x42) ||  // Parallels
                (mac[0] == 0x52 && mac[1] == 0x54 && mac[2] == 0x00))    // QEMU
            {
                Detail::g_detectedVM = skCrypt("VM MAC Address detected");
                Detail::g_vmDetected = true;
                return true;
            }
            pAdapter = pAdapter->Next;
        }
        return false;
    }

    /**
     * @brief 检查磁盘大小
     * 
     * 虚拟机的磁盘通常较小，如果磁盘小于 60GB 可能是虚拟机
     * 
     * @return true 检测到小磁盘 (可能是虚拟机)
     * @return false 磁盘大小正常
     */
    inline bool CheckVMDiskSize()
    {
        ULARGE_INTEGER freeBytesAvailable, totalNumberOfBytes, totalNumberOfFreeBytes;
        
        if (GetDiskFreeSpaceExA(skCrypt("C:\\"), &freeBytesAvailable, &totalNumberOfBytes, &totalNumberOfFreeBytes))
        {
            ULONGLONG totalGB = totalNumberOfBytes.QuadPart / (1024 * 1024 * 1024);
            if (totalGB < 60)
            {
                Detail::g_detectedVM = skCrypt("Small disk size (likely VM)");
                Detail::g_vmDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查虚拟机文件
     * 
     * 检查系统中是否存在虚拟机相关的驱动文件
     * 
     * @return true 检测到虚拟机文件
     * @return false 未检测到虚拟机文件
     */
    inline bool CheckVMFiles()
    {
        // 已知的虚拟机驱动文件列表
        const char* vmFiles[] = {
            skCrypt("C:\\Windows\\System32\\drivers\\vmmouse.sys"),   // VMware 鼠标驱动
            skCrypt("C:\\Windows\\System32\\drivers\\vmhgfs.sys"),    // VMware 共享文件夹
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxMouse.sys"), // VirtualBox 鼠标驱动
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxGuest.sys"), // VirtualBox 来宾驱动
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxSF.sys"),    // VirtualBox 共享文件夹
            skCrypt("C:\\Windows\\System32\\drivers\\VBoxVideo.sys"), // VirtualBox 视频驱动
            skCrypt("C:\\Windows\\System32\\drivers\\vmsrvc.sys"),    // VM 服务
            skCrypt("C:\\Windows\\System32\\drivers\\vpc-s3.sys"),    // Virtual PC S3
            skCrypt("C:\\Windows\\System32\\drivers\\vpcusb.sys"),    // Virtual PC USB
            skCrypt("C:\\Windows\\System32\\drivers\\vmci.sys")       // VMware CI
        };

        for (const char* file : vmFiles)
        {
            if (GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES)
            {
                Detail::g_detectedVM = std::string(skCrypt("VM File: ")) + file;
                Detail::g_vmDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查 Wine 兼容层
     * 
     * Wine 是 Linux 下的 Windows 兼容层
     * 
     * @return true 检测到 Wine
     * @return false 未检测到 Wine
     */
    inline bool CheckWine()
    {
        HMODULE hNtDll = GetModuleHandleA(skCrypt("ntdll.dll"));
        if (hNtDll)
        {
            // Wine 特有的函数
            if (GetProcAddress(hNtDll, skCrypt("wine_get_version")))
            {
                Detail::g_detectedVM = skCrypt("Wine detected");
                Detail::g_vmDetected = true;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 检查系统制造商
     * 
     * 通过注册表检查系统制造商是否为虚拟机厂商
     * 
     * @return true 检测到虚拟机制造商
     * @return false 未检测到虚拟机制造商
     */
    inline bool CheckSystemManufacturer()
    {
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
                // 已知的虚拟机制造商列表
                const char* vmManufacturers[] = {
                    skCrypt("VMware"),              // VMware
                    skCrypt("innotek"),             // VirtualBox (旧版)
                    skCrypt("Xen"),                 // Xen
                    skCrypt("Microsoft Corporation"), // Hyper-V
                    skCrypt("Parallels"),           // Parallels
                    skCrypt("QEMU")                 // QEMU
                };

                for (const char* vmMfr : vmManufacturers)
                {
                    if (strstr(manufacturer, vmMfr) != nullptr)
                    {
                        RegCloseKey(hKey);
                        Detail::g_detectedVM = std::string(skCrypt("VM Manufacturer: ")) + manufacturer;
                        Detail::g_vmDetected = true;
                        return true;
                    }
                }
            }
            RegCloseKey(hKey);
        }
        return false;
    }

    /**
     * @brief 获取虚拟机检测状态
     * 
     * @return true 已检测到虚拟机
     * @return false 未检测到虚拟机
     */
    inline bool IsVMDetected()
    {
        return Detail::g_vmDetected;
    }

    /**
     * @brief 获取检测到的虚拟机信息
     * 
     * @return std::string 虚拟机信息字符串
     */
    inline std::string GetDetectedVM()
    {
        return Detail::g_detectedVM;
    }

    /**
     * @brief 执行所有虚拟机检测
     * 
     * 依次调用所有检测方法进行全面的虚拟机检测
     */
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

    /**
     * @brief 检测是否运行在虚拟机中
     * 
     * 执行所有检测并返回结果
     * 
     * @return true 运行在虚拟机中
     * @return false 未运行在虚拟机中
     */
    inline bool IsRunningInVM()
    {
        RunAllChecks();
        return Detail::g_vmDetected;
    }
}
