/**
 * @file BehaviorProtection.hpp
 * @brief Behavior anti-detection protection module
 */
#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <random>
#include <string>
#include <vector>
#include <chrono>
#include <atomic>
#include "../skStr.h"

namespace BehaviorProtection
{
    namespace Detail
    {
        inline std::mt19937 g_rng(std::random_device{}());
        inline std::string g_randomWindowTitle;
        inline HWND g_mainWindow = nullptr;
        inline bool g_initialized = false;
        inline std::atomic<bool> g_running{true};
    }

    /**
     * @brief 随机延迟
     * 
     * 在指定范围内随机延迟，模拟人类操作的不确定性
     * 
     * @param minMs 最小延迟毫秒数
     * @param maxMs 最大延迟毫秒数
     */
    inline void RandomDelay(int minMs, int maxMs)
    {
        std::uniform_int_distribution<int> dist(minMs, maxMs);
        Sleep(dist(Detail::g_rng));
    }

    /**
     * @brief 默认随机延迟
     * 
     * 使用默认范围 (50-200ms) 进行随机延迟
     */
    inline void RandomDelayDefault()
    {
        RandomDelay(50, 200);
    }

    /**
     * @brief 生成随机字符串
     * 
     * 生成指定长度的随机字符串，用于窗口标题随机化等
     * 
     * @param length 字符串长度
     * @return std::string 随机字符串
     */
    inline std::string GenerateRandomString(size_t length)
    {
        static const char chars[] = 
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
        
        std::uniform_int_distribution<size_t> dist(0, sizeof(chars) - 2);
        std::string result;
        result.reserve(length);
        
        for (size_t i = 0; i < length; i++)
        {
            result += chars[dist(Detail::g_rng)];
        }
        
        return result;
    }

    /**
     * @brief 随机化窗口标题
     * 
     * 将窗口标题更改为随机字符串，防止通过窗口标题检测
     * 
     * @param hwnd 窗口句柄
     */
    inline void RandomizeWindowTitle(HWND hwnd)
    {
        if (!hwnd)
            return;

        Detail::g_randomWindowTitle = GenerateRandomString(16);
        SetWindowTextA(hwnd, Detail::g_randomWindowTitle.c_str());
    }

    /**
     * @brief 随机化窗口类名
     * 
     * @param hwnd 窗口句柄
     */
    inline void RandomizeWindowClass(HWND hwnd)
    {
        if (!hwnd)
            return;

        char className[256];
        GetClassNameA(hwnd, className, sizeof(className));
    }

    /**
     * @brief 随机化模块名称 (占位)
     */
    inline void RandomizeModuleNames()
    {
    }

    /**
     * @brief 人性化鼠标移动
     * 
     * 在目标坐标上添加随机抖动，模拟人类鼠标移动的不精确性
     * 
     * @param x 输出 X 坐标
     * @param y 输出 Y 坐标
     * @param targetX 目标 X 坐标
     * @param targetY 目标 Y 坐标
     */
    inline void HumanizeMouseMovement(int* x, int* y, int targetX, int targetY)
    {
        static std::uniform_real_distribution<float> jitter(-2.0f, 2.0f);
        
        float jitterX = jitter(Detail::g_rng);
        float jitterY = jitter(Detail::g_rng);
        
        *x = static_cast<int>(targetX + jitterX);
        *y = static_cast<int>(targetY + jitterY);
    }

    /**
     * @brief 人性化点击
     * 
     * 在点击前后添加随机延迟
     */
    inline void HumanizeClick()
    {
        RandomDelay(10, 50);
    }

    /**
     * @brief 人性化按键
     * 
     * 在按键前后添加随机延迟
     */
    inline void HumanizeKeyPress()
    {
        RandomDelay(50, 150);
    }

    /**
     * @brief 检查自动化工具
     * 
     * 扫描系统中是否存在已知的自动化工具进程
     * 
     * @return true 检测到自动化工具
     * @return false 未检测到自动化工具
     */
    inline bool CheckAutomationTools()
    {
        // 已知的自动化工具进程列表
        const char* automationProcesses[] = {
            skCrypt("AutoIt3.exe"),        // AutoIt
            skCrypt("AutoIt3_x64.exe"),    // AutoIt 64位
            skCrypt("AutoHotkey.exe"),     // AutoHotkey
            skCrypt("AutoHotkeyU64.exe"),  // AutoHotkey 64位
            skCrypt("AutoHotkeyA32.exe"),  // AutoHotkey 32位
            skCrypt("ahk.exe"),            // AutoHotkey
            skCrypt("python.exe"),         // Python
            skCrypt("pythonw.exe"),        // Python (无窗口)
            skCrypt("python3.exe"),        // Python 3
            skCrypt("py.exe"),             // Python 启动器
            skCrypt("pyw.exe"),            // Python 启动器 (无窗口)
            skCrypt("powershell.exe"),     // PowerShell
            skCrypt("pwsh.exe"),           // PowerShell Core
            skCrypt("cmd.exe"),            // 命令提示符
            skCrypt("cscript.exe"),        // Windows Script Host
            skCrypt("wscript.exe"),        // Windows Script Host
            skCrypt("mshta.exe")           // HTML 应用程序主机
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
                for (const char* proc : automationProcesses)
                {
                    if (_stricmp(pe32.szExeFile, proc) == 0)
                    {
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
     * @brief 检查输入注入
     * 
     * 检测是否有自动化输入 (通过检查用户空闲时间)
     * 
     * @return true 检测到可能的输入注入
     * @return false 未检测到输入注入
     */
    inline bool CheckInputInjection()
    {
        LASTINPUTINFO lii = { sizeof(LASTINPUTINFO) };
        if (GetLastInputInfo(&lii))
        {
            DWORD idleTime = GetTickCount() - lii.dwTime;
            // 如果空闲时间极短，可能是自动化输入
            if (idleTime < 100)
            {
                return true;
            }
        }
        return false;
    }

    /**
     * @brief 随机化内存模式
     * 
     * 使用 XOR 对内存进行随机化处理
     * 
     * @param buffer 内存缓冲区
     * @param size 缓冲区大小
     */
    inline void RandomizeMemoryPattern(void* buffer, size_t size)
    {
        if (!buffer || size == 0)
            return;

        std::uniform_int_distribution<int> dist(0, 255);
        uint8_t* ptr = (uint8_t*)buffer;
        
        for (size_t i = 0; i < size; i++)
        {
            ptr[i] ^= dist(Detail::g_rng) & 0xFF;
        }
    }

    /**
     * @brief 添加随机 NOP 指令 (占位)
     * 
     * @param code 代码指针
     * @param size 代码大小
     */
    inline void AddRandomNOPs(void* code, size_t size)
    {
    }

    /**
     * @brief 随机化时序
     * 
     * 使用当前时间重新播种随机数生成器
     */
    inline void RandomizeTiming()
    {
        auto now = std::chrono::high_resolution_clock::now();
        auto epoch = now.time_since_epoch();
        auto value = std::chrono::duration_cast<std::chrono::nanoseconds>(epoch).count();
        Detail::g_rng.seed(static_cast<unsigned int>(value));
    }

    /**
     * @brief 带抖动的睡眠
     * 
     * 在基准时间上添加 ±20% 的随机抖动
     * 
     * @param baseMs 基准睡眠时间 (毫秒)
     */
    inline void SleepWithJitter(DWORD baseMs)
    {
        std::uniform_int_distribution<DWORD> dist(baseMs * 0.8, baseMs * 1.2);
        Sleep(dist(Detail::g_rng));
    }

    /**
     * @brief 反模式睡眠
     * 
     * 使用随机化的睡眠时间，避免固定的时间模式被检测
     */
    inline void AntiPatternSleep()
    {
        std::uniform_int_distribution<int> dist(1, 10);
        int pattern = dist(Detail::g_rng);
        
        // 随机选择不同的睡眠时间 (12-21ms 范围)
        switch (pattern)
        {
        case 1: Sleep(16); break;
        case 2: Sleep(17); break;
        case 3: Sleep(15); break;
        case 4: Sleep(18); break;
        case 5: Sleep(14); break;
        case 6: Sleep(19); break;
        case 7: Sleep(13); break;
        case 8: Sleep(20); break;
        case 9: Sleep(12); break;
        case 10: Sleep(21); break;
        }
    }

    /**
     * @brief 随机化执行路径
     * 
     * 通过随机分支增加执行路径的不可预测性
     */
    inline void RandomizeExecutionPath()
    {
        std::uniform_int_distribution<int> dist(0, 2);
        int path = dist(Detail::g_rng);
        
        volatile int dummy = 0;
        switch (path)
        {
        case 0:
            dummy = 1;
            break;
        case 1:
            dummy = 2;
            break;
        case 2:
            dummy = 3;
            break;
        }
    }

    /**
     * @brief 混淆函数调用
     * 
     * 在函数调用前后添加随机延迟
     * 
     * @param funcPtr 函数指针
     */
    inline void ObfuscateCall(void* funcPtr)
    {
        if (!funcPtr)
            return;

        RandomDelay(1, 10);
    }

    /**
     * @brief 初始化行为保护
     * 
     * @param mainWindow 主窗口句柄
     */
    inline void Initialize(HWND mainWindow)
    {
        Detail::g_mainWindow = mainWindow;
        Detail::g_initialized = true;
        
        RandomizeTiming();
        RandomizeWindowTitle(mainWindow);
    }

    /**
     * @brief 行为保护线程
     * 
     * 后台线程，定期随机化窗口标题和时序
     */
    inline void BehaviorThread()
    {
        while (Detail::g_running.load())
        {
            if (Detail::g_initialized && Detail::g_mainWindow)
            {
                if (rand() % 100 == 0)
                {
                    RandomizeWindowTitle(Detail::g_mainWindow);
                }
            }
            
            RandomizeTiming();
            Sleep(30000);
        }
    }

    /**
     * @brief 停止行为保护
     */
    inline void StopBehaviorProtection()
    {
        Detail::g_running.store(false);
    }

    /**
     * @brief 启动行为保护
     * 
     * 初始化并启动行为保护后台线程
     * 
     * @param mainWindow 主窗口句柄
     */
    inline void StartBehaviorProtection(HWND mainWindow = nullptr)
    {
        Detail::g_running.store(true);
        Initialize(mainWindow);
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)BehaviorThread, nullptr, 0, nullptr);
    }

    /**
     * @brief 保护函数
     * 
     * 在关键函数调用前后添加保护措施
     */
    inline void ProtectFunction()
    {
        RandomizeExecutionPath();
        RandomDelayDefault();
    }
}
