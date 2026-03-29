#pragma once

#include "AntiDebug.hpp"
#include "AntiVM.hpp"
#include "AntiAnalysis.hpp"
#include "MemoryProtection.hpp"
#include "BehaviorProtection.hpp"
#include <Windows.h>
#include <iostream>
#include <string>
#include <functional>
#include <mutex>
#include <atomic>
#include "../skStr.h"

namespace Protection
{
    namespace Detail
    {
        inline std::atomic<bool> g_initialized{false};
        inline std::atomic<bool> g_threatDetected{false};
        inline std::string g_threatInfo;
        inline std::mutex g_threatMutex;
        inline HWND g_mainWindow = nullptr;
        inline std::atomic<bool> g_running{true};

        inline void OnThreatDetected(const std::string& threat)
        {
            g_threatDetected.store(true);
            std::lock_guard<std::mutex> lock(g_threatMutex);
            g_threatInfo = threat;
        }

        inline void ProtectionMonitorThread()
        {
            while (g_running.load())
            {
                if (AntiDebug::IsDebugged())
                {
                    OnThreatDetected(std::string("Debugger detected"));
                }

                if (AntiVM::IsVMDetected())
                {
                    OnThreatDetected(AntiVM::GetDetectedVM());
                }

                if (AntiAnalysis::IsAnalysisDetected())
                {
                    OnThreatDetected(AntiAnalysis::GetDetectedTool());
                }

                if (MemoryProtection::IsTampered())
                {
                    OnThreatDetected(std::string("Memory tampering detected"));
                }

                Sleep(1000);
            }
        }
    }

    inline bool Initialize(HWND mainWindow = nullptr)
    {
        if (Detail::g_initialized)
            return true;

        Detail::g_mainWindow = mainWindow;

        // TEMPORARILY DISABLED: VM Detection for testing
        std::cout << "[Protection] VM detection DISABLED for testing" << std::endl;
        /*
        std::cout << "[Protection] Checking for VM..." << std::endl;
        if (AntiVM::IsRunningInVM())
        {
            std::cout << "[Protection] VM detected!" << std::endl;
            Detail::OnThreatDetected(AntiVM::GetDetectedVM());
            system("pause");
            return false;
        }
        */

        std::cout << "[Protection] Checking for analysis tools..." << std::endl;
        if (AntiAnalysis::IsUnderAnalysis())
        {
            std::cout << "[Protection] Analysis tool detected!" << std::endl;
            Detail::OnThreatDetected(AntiAnalysis::GetDetectedTool());
            system("pause");
            return false;
        }

        std::cout << "[Protection] Starting anti-debug..." << std::endl;
        AntiDebug::Start();

        std::cout << "[Protection] Initializing code protection..." << std::endl;
        MemoryProtection::InitializeCodeProtection();
        MemoryProtection::StartIntegrityMonitor();

        std::cout << "[Protection] Starting behavior protection..." << std::endl;
        BehaviorProtection::StartBehaviorProtection(mainWindow);

        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)Detail::ProtectionMonitorThread, nullptr, 0, nullptr);

        Detail::g_initialized = true;
        std::cout << "[Protection] Initialization complete!" << std::endl;
        return true;
    }

    inline bool IsThreatDetected()
    {
        return Detail::g_threatDetected;
    }

    inline std::string GetThreatInfo()
    {
        std::lock_guard<std::mutex> lock(Detail::g_threatMutex);
        return Detail::g_threatInfo;
    }

    inline bool IsSafe()
    {
        return Detail::g_initialized && !Detail::g_threatDetected;
    }

    inline void RunQuickCheck()
    {
        AntiDebug::RunAllChecks();
        AntiVM::RunAllChecks();
        AntiAnalysis::RunAllChecks();
    }

    inline void RunFullCheck()
    {
        RunQuickCheck();
        MemoryProtection::CheckMemoryIntegrity();
    }

    inline void Protect()
    {
        BehaviorProtection::ProtectFunction();
    }

    inline void SecureDelay(int minMs, int maxMs)
    {
        BehaviorProtection::RandomDelay(minMs, maxMs);
    }

    inline void SecureDelayDefault()
    {
        BehaviorProtection::RandomDelayDefault();
    }

    inline void SecureSleep(DWORD ms)
    {
        BehaviorProtection::SleepWithJitter(ms);
    }

    inline void RandomizeWindow()
    {
        if (Detail::g_mainWindow)
        {
            BehaviorProtection::RandomizeWindowTitle(Detail::g_mainWindow);
        }
    }

    inline void* SecureAlloc(size_t size)
    {
        return MemoryProtection::AllocateProtectedMemory(size);
    }

    inline void SecureFree(void* ptr)
    {
        MemoryProtection::FreeProtectedMemory(ptr);
    }

    inline void SecureClear(void* ptr, size_t size)
    {
        MemoryProtection::ClearMemory(ptr, size);
    }

    inline void SecureEncrypt(void* buffer, size_t size, uint8_t key)
    {
        MemoryProtection::EncryptBuffer(buffer, size, key);
    }

    inline void SecureDecrypt(void* buffer, size_t size, uint8_t key)
    {
        MemoryProtection::DecryptBuffer(buffer, size, key);
    }

    inline void HumanizeInput()
    {
        BehaviorProtection::HumanizeClick();
    }

    inline void AntiPatternSleep()
    {
        BehaviorProtection::AntiPatternSleep();
    }

    inline bool CheckEnvironment()
    {
        if (AntiVM::IsRunningInVM())
        {
            return false;
        }

        if (AntiAnalysis::IsUnderAnalysis())
        {
            return false;
        }

        if (AntiDebug::IsDebugged())
        {
            return false;
        }

        return true;
    }

    inline void SetMainWindow(HWND hwnd)
    {
        Detail::g_mainWindow = hwnd;
        BehaviorProtection::Initialize(hwnd);
    }

    namespace Actions
    {
        inline void Exit()
        {
            ExitProcess(0);
        }

        inline void Crash()
        {
            int* ptr = nullptr;
            *ptr = 0;
        }

        inline void Hang()
        {
            while (true)
            {
                Sleep(INFINITE);
            }
        }

        inline void Corrupt()
        {
            HMODULE hModule = GetModuleHandleA(NULL);
            if (hModule)
            {
                PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
                dosHeader->e_magic = 0;
            }
        }

        inline void FakeCrash()
        {
            MessageBoxA(nullptr, 
                skCrypt("Application has stopped working"), 
                skCrypt("Error"), 
                MB_ICONERROR | MB_OK);
            Exit();
        }
    }

    inline void HandleThreat(bool exit = true)
    {
        if (exit)
        {
            Actions::Exit();
        }
    }

    inline void SafeExecute(std::function<void()> func, bool checkEnvironment = true)
    {
        if (checkEnvironment && !CheckEnvironment())
        {
            return;
        }

        Protect();
        func();
        SecureDelayDefault();
    }

    template<typename T>
    inline T SafeExecute(std::function<T()> func, T defaultValue, bool checkEnvironment = true)
    {
        if (checkEnvironment && !CheckEnvironment())
        {
            return defaultValue;
        }

        Protect();
        T result = func();
        SecureDelayDefault();
        return result;
    }
}
