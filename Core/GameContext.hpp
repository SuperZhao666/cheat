#pragma once
#include <mutex>
#include <memory>
#include <atomic>
#include <functional>
#include "ErrorSystem.hpp"
#include "ThreadSafeContainer.hpp"
#include <Windows.h>
#include <cstdint>

// 前向声明
namespace UE4Structs
{
    struct FVector;
    struct ValEntity;
    struct ValEntity2;
}

namespace Core
{
/**
 * @brief 游戏状态结构
 * 
 * 存储游戏相关的状态信息
 */
struct GameState
{
    uintptr_t playerController = 0;
    uintptr_t playerCameraManager = 0;
    uintptr_t localPlayer = 0;
    uintptr_t worldPtr = 0;
    uintptr_t myUniqueID = 0;
    int myTeamID = 0;
    int processId = 0;
    
    void Reset()
    {
        playerController = 0;
        playerCameraManager = 0;
        localPlayer = 0;
        worldPtr = 0;
        myUniqueID = 0;
        myTeamID = 0;
        processId = 0;
    }
};

/**
 * @brief 驱动状态结构
 * 
 * 存储驱动相关的状态信息
 */
struct DriverState
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    uintptr_t virtualAddress = 0;
    uintptr_t virtualBase = 0;
    bool isLoaded = false;
    
    void Reset()
    {
        handle = INVALID_HANDLE_VALUE;
        virtualAddress = 0;
        virtualBase = 0;
        isLoaded = false;
    }
};

/**
 * @brief 覆盖层状态结构
 * 
 * 存储覆盖层相关的状态信息
 */
struct OverlayState
{
    HWND mainWindow = NULL;
    HWND gameWindow = NULL;
    int width = 0;
    int height = 0;
    bool isVisible = true;
    bool isRunning = false;
    
    void Reset()
    {
        mainWindow = NULL;
        gameWindow = NULL;
        width = 0;
        height = 0;
        isVisible = true;
        isRunning = false;
    }
};

/**
 * @brief 游戏上下文管理类
 * 
 * 单例模式，集中管理所有全局状态。
 * 提供线程安全的访问接口。
 */
class GameContext
{
private:
    // 状态数据
    GameState m_gameState;
    DriverState m_driverState;
    OverlayState m_overlayState;
    
    // 互斥锁
    mutable std::shared_mutex m_gameMutex;
    mutable std::shared_mutex m_driverMutex;
    mutable std::shared_mutex m_overlayMutex;
    
    // 初始化标志
    std::atomic<bool> m_initialized{false};
    
    // 单例
    static std::unique_ptr<GameContext> s_instance;
    static std::mutex s_instanceMutex;
    
    // 状态变更回调
    std::function<void()> m_onGameStateChanged;
    std::function<void()> m_onDriverStateChanged;
    
    GameContext() = default;

public:
    /**
     * @brief 获取单例实例
     * 
     * @return GameContext& 实例引用
     */
    static GameContext& Instance()
    {
        std::lock_guard lock(s_instanceMutex);
        if (!s_instance)
        {
            s_instance = std::unique_ptr<GameContext>(new GameContext());
        }
        return *s_instance;
    }
    
    GameContext(const GameContext&) = delete;
    GameContext& operator=(const GameContext&) = delete;
    
    /**
     * @brief 初始化上下文
     * 
     * @return true 成功
     * @return false 失败
     */
    bool Initialize()
    {
        if (m_initialized.load(std::memory_order_acquire))
            return true;
        
        m_initialized.store(true, std::memory_order_release);
        return true;
    }
    
    /**
     * @brief 关闭上下文
     */
    void Shutdown()
    {
        if (!m_initialized.load(std::memory_order_acquire))
            return;
        
        // 清理驱动
        {
            std::unique_lock lock(m_driverMutex);
            if (m_driverState.handle != INVALID_HANDLE_VALUE)
            {
                CloseHandle(m_driverState.handle);
            }
            m_driverState.Reset();
        }
        
        // 清理游戏状态
        {
            std::unique_lock lock(m_gameMutex);
            m_gameState.Reset();
        }
        
        // 清理覆盖层状态
        {
            std::unique_lock lock(m_overlayMutex);
            m_overlayState.Reset();
        }
        
        m_initialized.store(false, std::memory_order_release);
    }
    
    // ==================== 游戏状态访问 ====================
    
    GameState GetGameState() const
    {
        std::shared_lock lock(m_gameMutex);
        return m_gameState;
    }
    
    void SetGameState(const GameState& state)
    {
        std::unique_lock lock(m_gameMutex);
        m_gameState = state;
        if (m_onGameStateChanged)
            m_onGameStateChanged();
    }
    
    uintptr_t GetPlayerController() const
    {
        std::shared_lock lock(m_gameMutex);
        return m_gameState.playerController;
    }
    
    void SetPlayerController(uintptr_t value)
    {
        std::unique_lock lock(m_gameMutex);
        m_gameState.playerController = value;
    }
    
    uintptr_t GetWorldPtr() const
    {
        std::shared_lock lock(m_gameMutex);
        return m_gameState.worldPtr;
    }
    
    void SetWorldPtr(uintptr_t value)
    {
        std::unique_lock lock(m_gameMutex);
        m_gameState.worldPtr = value;
    }
    
    int GetProcessId() const
    {
        std::shared_lock lock(m_gameMutex);
        return m_gameState.processId;
    }
    
    void SetProcessId(int value)
    {
        std::unique_lock lock(m_gameMutex);
        m_gameState.processId = value;
    }
    
    int GetMyTeamID() const
    {
        std::shared_lock lock(m_gameMutex);
        return m_gameState.myTeamID;
    }
    
    void SetMyTeamID(int value)
    {
        std::unique_lock lock(m_gameMutex);
        m_gameState.myTeamID = value;
    }
    
    // ==================== 驱动状态访问 ====================
    
    DriverState GetDriverState() const
    {
        std::shared_lock lock(m_driverMutex);
        return m_driverState;
    }
    
    void SetDriverState(const DriverState& state)
    {
        std::unique_lock lock(m_driverMutex);
        m_driverState = state;
        if (m_onDriverStateChanged)
            m_onDriverStateChanged();
    }
    
    HANDLE GetDriverHandle() const
    {
        std::shared_lock lock(m_driverMutex);
        return m_driverState.handle;
    }
    
    void SetDriverHandle(HANDLE value)
    {
        std::unique_lock lock(m_driverMutex);
        m_driverState.handle = value;
    }
    
    bool IsDriverLoaded() const
    {
        std::shared_lock lock(m_driverMutex);
        return m_driverState.isLoaded;
    }
    
    void SetDriverLoaded(bool value)
    {
        std::unique_lock lock(m_driverMutex);
        m_driverState.isLoaded = value;
    }
    
    uintptr_t GetVirtualAddress() const
    {
        std::shared_lock lock(m_driverMutex);
        return m_driverState.virtualAddress;
    }
    
    void SetVirtualAddress(uintptr_t value)
    {
        std::unique_lock lock(m_driverMutex);
        m_driverState.virtualAddress = value;
    }
    
    uintptr_t GetVirtualBase() const
    {
        std::shared_lock lock(m_driverMutex);
        return m_driverState.virtualBase;
    }
    
    void SetVirtualBase(uintptr_t value)
    {
        std::unique_lock lock(m_driverMutex);
        m_driverState.virtualBase = value;
    }
    
    // ==================== 覆盖层状态访问 ====================
    
    OverlayState GetOverlayState() const
    {
        std::shared_lock lock(m_overlayMutex);
        return m_overlayState;
    }
    
    void SetOverlayState(const OverlayState& state)
    {
        std::unique_lock lock(m_overlayMutex);
        m_overlayState = state;
    }
    
    HWND GetMainWindow() const
    {
        std::shared_lock lock(m_overlayMutex);
        return m_overlayState.mainWindow;
    }
    
    void SetMainWindow(HWND value)
    {
        std::unique_lock lock(m_overlayMutex);
        m_overlayState.mainWindow = value;
    }
    
    HWND GetGameWindow() const
    {
        std::shared_lock lock(m_overlayMutex);
        return m_overlayState.gameWindow;
    }
    
    void SetGameWindow(HWND value)
    {
        std::unique_lock lock(m_overlayMutex);
        m_overlayState.gameWindow = value;
    }
    
    bool IsOverlayRunning() const
    {
        std::shared_lock lock(m_overlayMutex);
        return m_overlayState.isRunning;
    }
    
    void SetOverlayRunning(bool value)
    {
        std::unique_lock lock(m_overlayMutex);
        m_overlayState.isRunning = value;
    }
    
    // ==================== 回调设置 ====================
    
    void SetOnGameStateChanged(std::function<void()> callback)
    {
        std::unique_lock lock(m_gameMutex);
        m_onGameStateChanged = std::move(callback);
    }
    
    void SetOnDriverStateChanged(std::function<void()> callback)
    {
        std::unique_lock lock(m_driverMutex);
        m_onDriverStateChanged = std::move(callback);
    }
    
    // ==================== 便捷方法 ====================
    
    /**
     * @brief 检查是否已初始化
     * 
     * @return true 已初始化
     */
    bool IsInitialized() const
    {
        return m_initialized.load(std::memory_order_acquire);
    }
    
    /**
     * @brief 重置所有状态
     */
    void ResetAll()
    {
        {
            std::unique_lock lock(m_gameMutex);
            m_gameState.Reset();
        }
        {
            std::unique_lock lock(m_driverMutex);
            m_driverState.Reset();
        }
        {
            std::unique_lock lock(m_overlayMutex);
            m_overlayState.Reset();
        }
    }
};

// 静态成员初始化
inline std::unique_ptr<GameContext> GameContext::s_instance = nullptr;
inline std::mutex GameContext::s_instanceMutex;

// 全局访问宏
#define g_Context Core::GameContext::Instance()

}
