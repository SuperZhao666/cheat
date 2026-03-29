#pragma once
#include <string>
#include <functional>
#include <mutex>
#include <atomic>
#include <sstream>
#include <ctime>
#include <iomanip>

namespace Core
{
/**
 * @brief 错误码枚举
 * 
 * 统一的错误码定义，覆盖所有模块
 */
enum class ErrorCode : int
{
    // 成功
    Success = 0,
    
    // 通用错误 (1-99)
    Unknown = 1,
    InvalidParameter = 2,
    NullPointer = 3,
    OutOfRange = 4,
    Timeout = 5,
    NotInitialized = 6,
    AlreadyInitialized = 7,
    
    // 驱动相关错误 (100-199)
    DriverNotFound = 100,
    DriverLoadFailed = 101,
    DriverUnloadFailed = 102,
    DriverCommunicationFailed = 103,
    DriverAlreadyOpen = 104,
    
    // 进程相关错误 (200-299)
    ProcessNotFound = 200,
    ProcessAccessDenied = 201,
    ProcessAlreadyRunning = 202,
    
    // 内存相关错误 (300-399)
    MemoryReadFailed = 300,
    MemoryWriteFailed = 301,
    MemoryAllocationFailed = 302,
    InvalidAddress = 303,
    GuardedAddress = 304,
    
    // 覆盖层相关错误 (400-499)
    OverlayInitFailed = 400,
    DirectXInitFailed = 401,
    WindowCreationFailed = 402,
    
    // 保护相关错误 (500-599)
    VMDetected = 500,
    DebuggerDetected = 501,
    AnalysisToolDetected = 502,
    
    // 配置相关错误 (600-699)
    ConfigNotFound = 600,
    ConfigParseError = 601,
    ConfigSaveError = 602
};

/**
 * @brief 错误信息类
 * 
 * 包含错误码、消息和上下文信息
 */
class Error
{
private:
    ErrorCode m_code;
    std::string m_message;
    std::string m_context;
    std::string m_file;
    int m_line;

public:
    Error()
        : m_code(ErrorCode::Success)
        , m_line(0)
    {}
    
    Error(ErrorCode code, const std::string& message, 
          const std::string& context = "",
          const std::string& file = "", int line = 0)
        : m_code(code)
        , m_message(message)
        , m_context(context)
        , m_file(file)
        , m_line(line)
    {}
    
    ErrorCode Code() const { return m_code; }
    const std::string& Message() const { return m_message; }
    const std::string& Context() const { return m_context; }
    const std::string& File() const { return m_file; }
    int Line() const { return m_line; }
    
    bool IsSuccess() const { return m_code == ErrorCode::Success; }
    bool IsError() const { return m_code != ErrorCode::Success; }
    
    /**
     * @brief 获取完整的错误描述
     * 
     * @return std::string 格式化的错误信息
     */
    std::string ToString() const
    {
        if (IsSuccess())
            return "Success";
        
        std::ostringstream oss;
        oss << "Error[" << static_cast<int>(m_code) << "]: " << m_message;
        
        if (!m_context.empty())
            oss << " (Context: " << m_context << ")";
        
        if (!m_file.empty() && m_line > 0)
            oss << " at " << m_file << ":" << m_line;
        
        return oss.str();
    }
    
    /**
     * @brief 获取错误码名称
     * 
     * @return std::string 错误码名称
     */
    std::string CodeName() const
    {
        switch (m_code)
        {
            case ErrorCode::Success: return "Success";
            case ErrorCode::Unknown: return "Unknown";
            case ErrorCode::InvalidParameter: return "InvalidParameter";
            case ErrorCode::NullPointer: return "NullPointer";
            case ErrorCode::OutOfRange: return "OutOfRange";
            case ErrorCode::Timeout: return "Timeout";
            case ErrorCode::NotInitialized: return "NotInitialized";
            case ErrorCode::AlreadyInitialized: return "AlreadyInitialized";
            case ErrorCode::DriverNotFound: return "DriverNotFound";
            case ErrorCode::DriverLoadFailed: return "DriverLoadFailed";
            case ErrorCode::DriverUnloadFailed: return "DriverUnloadFailed";
            case ErrorCode::DriverCommunicationFailed: return "DriverCommunicationFailed";
            case ErrorCode::DriverAlreadyOpen: return "DriverAlreadyOpen";
            case ErrorCode::ProcessNotFound: return "ProcessNotFound";
            case ErrorCode::ProcessAccessDenied: return "ProcessAccessDenied";
            case ErrorCode::ProcessAlreadyRunning: return "ProcessAlreadyRunning";
            case ErrorCode::MemoryReadFailed: return "MemoryReadFailed";
            case ErrorCode::MemoryWriteFailed: return "MemoryWriteFailed";
            case ErrorCode::MemoryAllocationFailed: return "MemoryAllocationFailed";
            case ErrorCode::InvalidAddress: return "InvalidAddress";
            case ErrorCode::GuardedAddress: return "GuardedAddress";
            case ErrorCode::OverlayInitFailed: return "OverlayInitFailed";
            case ErrorCode::DirectXInitFailed: return "DirectXInitFailed";
            case ErrorCode::WindowCreationFailed: return "WindowCreationFailed";
            case ErrorCode::VMDetected: return "VMDetected";
            case ErrorCode::DebuggerDetected: return "DebuggerDetected";
            case ErrorCode::AnalysisToolDetected: return "AnalysisToolDetected";
            case ErrorCode::ConfigNotFound: return "ConfigNotFound";
            case ErrorCode::ConfigParseError: return "ConfigParseError";
            case ErrorCode::ConfigSaveError: return "ConfigSaveError";
            default: return "UnknownErrorCode";
        }
    }
};

/**
 * @brief 错误处理回调类型
 */
using ErrorCallback = std::function<void(const Error&)>;

/**
 * @brief 错误处理器
 * 
 * 全局错误处理中心，支持回调注册和错误报告
 */
class ErrorHandler
{
private:
    ErrorCallback m_callback;
    mutable std::mutex m_mutex;
    std::atomic<bool> m_enabled{true};
    
    // 单例模式
    ErrorHandler() = default;
    
public:
    static ErrorHandler& Instance()
    {
        static ErrorHandler instance;
        return instance;
    }
    
    ErrorHandler(const ErrorHandler&) = delete;
    ErrorHandler& operator=(const ErrorHandler&) = delete;
    
    /**
     * @brief 设置错误回调
     * 
     * @param callback 回调函数
     */
    void SetCallback(ErrorCallback callback)
    {
        std::lock_guard lock(m_mutex);
        m_callback = std::move(callback);
    }
    
    /**
     * @brief 启用/禁用错误处理
     * 
     * @param enabled 是否启用
     */
    void SetEnabled(bool enabled)
    {
        m_enabled.store(enabled, std::memory_order_release);
    }
    
    /**
     * @brief 报告错误
     * 
     * @param error 错误对象
     */
    void Report(const Error& error)
    {
        if (!m_enabled.load(std::memory_order_acquire))
            return;
        
        std::lock_guard lock(m_mutex);
        if (m_callback)
        {
            m_callback(error);
        }
    }
    
    /**
     * @brief 报告错误（便捷方法）
     * 
     * @param code 错误码
     * @param message 错误消息
     * @param context 上下文
     */
    void Report(ErrorCode code, const std::string& message, 
                const std::string& context = "")
    {
        Report(Error(code, message, context));
    }
};

/**
 * @brief 结果类型（类似 Rust 的 Result）
 * 
 * 用于函数返回值，可以是成功值或错误
 * 
 * @tparam T 成功时的值类型
 */
template<typename T>
class Result
{
private:
    T m_value;
    Error m_error;
    bool m_hasValue;

public:
    // 成功构造
    Result(T value)
        : m_value(std::move(value))
        , m_hasValue(true)
    {}
    
    // 错误构造
    Result(const Error& error)
        : m_error(error)
        , m_hasValue(false)
    {}
    
    // 错误构造（便捷）
    Result(ErrorCode code, const std::string& message)
        : m_error(code, message)
        , m_hasValue(false)
    {}
    
    bool IsSuccess() const { return m_hasValue; }
    bool IsError() const { return !m_hasValue; }
    
    const T& Value() const 
    { 
        return m_value; 
    }
    
    T& Value() 
    { 
        return m_value; 
    }
    
    const Error& GetError() const 
    { 
        return m_error; 
    }
    
    /**
     * @brief 获取值或默认值
     * 
     * @param defaultValue 默认值
     * @return T 值或默认值
     */
    T ValueOr(T defaultValue) const
    {
        return m_hasValue ? m_value : defaultValue;
    }
    
    /**
     * @brief 映射成功值
     * 
     * @tparam U 新类型
     * @param mapper 映射函数
     * @return Result<U> 新结果
     */
    template<typename U, typename F>
    Result<U> Map(F&& mapper) const
    {
        if (IsSuccess())
            return Result<U>(mapper(m_value));
        return Result<U>(m_error);
    }
};

/**
 * @brief 无值结果特化
 */
template<>
class Result<void>
{
private:
    Error m_error;
    bool m_success;

public:
    // 成功构造
    Result() : m_success(true) {}
    
    // 错误构造
    Result(const Error& error)
        : m_error(error)
        , m_success(false)
    {}
    
    // 错误构造（便捷）
    Result(ErrorCode code, const std::string& message)
        : m_error(code, message)
        , m_success(false)
    {}
    
    bool IsSuccess() const { return m_success; }
    bool IsError() const { return !m_success; }
    const Error& GetError() const { return m_error; }
};

// 便捷宏定义
#define ERROR_REPORT(code, message) \
    Core::ErrorHandler::Instance().Report(code, message)

#define ERROR_REPORT_CTX(code, message, context) \
    Core::ErrorHandler::Instance().Report(code, message, context)

#define MAKE_ERROR(code, message) \
    Core::Error(code, message, "", __FILE__, __LINE__)

#define MAKE_ERROR_CTX(code, message, context) \
    Core::Error(code, message, context, __FILE__, __LINE__)

}
