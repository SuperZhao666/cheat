#pragma once
#include <Windows.h>
#include <cstddef>
#include <fstream>
#include <atlbase.h>
#include <atlconv.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <mutex>
#include <random>
#include "../skStr.h"

/**
 * @brief 驱动内部命名空间，包含全局互斥锁定义
 * 
 * 用于多线程环境下的线程同步，确保驱动操作和日志记录的线程安全
 */
namespace DriverDetail
{
    inline std::mutex g_driverMutex;
    inline std::mutex g_logMutex;
}

/**
 * @brief 生成指定长度的随机字符串
 * 
 * 用于生成随机标识符，增强代码混淆和安全性
 * 
 * @param length 生成的字符串长度，默认为12
 * @return std::string 由字母和数字组成的随机字符串
 * 
 * @note 使用线程局部存储的随机数引擎，确保多线程环境下的安全性
 */
inline std::string randomisim(size_t length = 12)
{
    static const std::string allowed_chars{ "0123456789abcdefghjklmnoprstuvqyzABCDEFGHIJKLMNOPRSTUVYZ" };
    static thread_local std::default_random_engine randomEngine(std::random_device{}());
    static thread_local std::uniform_int_distribution<int> randomDistribution(0, allowed_chars.size() - 1);
    std::string id(length ? length : 12, '\0');
    for (size_t i = 0; i < length; i++) {
        id[i] = allowed_chars[randomDistribution(randomEngine)];
    }
    return id;
}

/**
 * @brief 获取虚拟地址的全局引用
 * 
 * 用于存储和保护模式下的地址转换基址
 * 
 * @return ptrdiff_t& 虚拟地址的静态引用
 */
inline ptrdiff_t& GetVirtualAddy()
{
    static ptrdiff_t virtualaddy = 0;
    return virtualaddy;
}

/**
 * @brief 获取虚拟基址的全局引用
 * 
 * 用于存储目标进程的模块基址
 * 
 * @return ptrdiff_t& 虚拟基址的静态引用
 */
inline ptrdiff_t& GetVirtualBase()
{
    static ptrdiff_t virtualbase = 0;
    return virtualbase;
}

#define virtualaddy GetVirtualAddy()
#define virtualbase GetVirtualBase()

/**
 * @brief 驱动配置常量命名空间
 * 
 * 定义驱动操作中使用的各种常量，包括地址范围限制和内存池标签
 */
namespace DriverConfig
{
    constexpr uintptr_t MIN_VALID_ADDRESS = 0x10000;
    constexpr uintptr_t MAX_USER_ADDRESS = 0x7FFFFFFFFFFF;
    constexpr uintptr_t KERNEL_SPACE_START = 0xFFFF800000000000;
    constexpr size_t GUARDED_REGION_SIZE = 0x200000;
    constexpr ULONG POOL_TAG_CONT = 'TnoC';
}

/**
 * @brief 日志记录器类
 * 
 * 提供线程安全的日志记录功能，支持多种日志级别
 * 日志文件存储在系统临时目录，程序退出时自动删除
 */
class Logger {
private:
    std::ofstream logFile;
    bool enabled;
    std::string logPath;

public:
    /**
     * @brief 构造函数，初始化日志记录器
     * 
     * 在系统临时目录创建随机命名的日志文件
     */
    Logger() : enabled(false), logPath("") {
        char tempPath[MAX_PATH];
        if (GetTempPathA(MAX_PATH, tempPath) > 0) {
            logPath = std::string(tempPath) + randomisim(8) + ".tmp";
        } else {
            logPath = randomisim(12) + ".tmp";
        }
        
        logFile.open(logPath, std::ios::out | std::ios::app);
        enabled = logFile.is_open();
        
        if (enabled) {
            logInternal("Logger initialized");
        }
    }
    
    /**
     * @brief 析构函数，清理日志资源
     * 
     * 关闭日志文件并删除临时日志文件
     */
    ~Logger() {
        if (enabled) {
            logInternal("Logger closed");
            logFile.close();
        }
        
        if (!logPath.empty()) {
            DeleteFileA(logPath.c_str());
        }
    }
    
    /**
     * @brief 内部日志记录函数
     * 
     * @param message 日志消息内容
     * @param level 日志级别，默认为"INFO"
     */
    void logInternal(const std::string& message, const std::string& level = "INFO") {
        if (!enabled) return;
        
        SYSTEMTIME st;
        GetLocalTime(&st);
        
        std::stringstream ss;
        ss << std::setw(4) << st.wYear << "-" 
           << std::setw(2) << std::setfill('0') << st.wMonth << "-" 
           << std::setw(2) << std::setfill('0') << st.wDay << " " 
           << std::setw(2) << std::setfill('0') << st.wHour << ":" 
           << std::setw(2) << std::setfill('0') << st.wMinute << ":" 
           << std::setw(2) << std::setfill('0') << st.wSecond << "." 
           << std::setw(3) << std::setfill('0') << st.wMilliseconds;
        
        logFile << "[" << ss.str() << "] [" << level << "] " << message << std::endl;
        logFile.flush();
    }
    
    /**
     * @brief 线程安全的日志记录函数
     * 
     * @param message 日志消息内容
     * @param level 日志级别，默认为"INFO"
     */
    void log(const std::string& message, const std::string& level = "INFO") {
        std::lock_guard<std::mutex> lock(DriverDetail::g_logMutex);
        logInternal(message, level);
    }
    
    /**
     * @brief 记录INFO级别日志
     * @param message 日志消息内容
     */
    void info(const std::string& message) {
        log(message, "INFO");
    }
    
    /**
     * @brief 记录ERROR级别日志
     * @param message 日志消息内容
     */
    void error(const std::string& message) {
        log(message, "ERROR");
    }
    
    /**
     * @brief 记录WARNING级别日志
     * @param message 日志消息内容
     */
    void warning(const std::string& message) {
        log(message, "WARNING");
    }
    
    /**
     * @brief 记录DEBUG级别日志
     * @param message 日志消息内容
     */
    void debug(const std::string& message) {
        log(message, "DEBUG");
    }
    
    /**
     * @brief 禁用日志记录
     */
    void disable() {
        enabled = false;
    }
};

/**
 * @brief 获取全局日志记录器实例
 * 
 * 使用静态局部变量实现单例模式，确保全局只有一个日志记录器
 * 
 * @return Logger& 全局日志记录器的引用
 */
inline Logger& GetGlobalLogger()
{
    static Logger g_logger;
    return g_logger;
}

#define g_logger GetGlobalLogger()

/**
 * @brief 内存读写IO控制码
 * 用于与内核驱动通信，执行内存读写操作
 */
#define readio CTL_CODE(FILE_DEVICE_UNKNOWN, 0xa69aB5dE, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)

/**
 * @brief 获取基址IO控制码
 * 用于与内核驱动通信，获取目标进程模块基址
 */
#define baseadress CTL_CODE(FILE_DEVICE_UNKNOWN, 0xfA5b9b46, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)

/**
 * @brief 获取覆盖层名称
 * @return std::string& 随机生成的覆盖层名称引用
 */
inline std::string& GetOverlayName()
{
    static std::string overlayname = randomisim(12);
    return overlayname;
}

/**
 * @brief 获取第二个覆盖层名称
 * @return std::string& 随机生成的第二个覆盖层名称引用
 */
inline std::string& GetOverlayName2()
{
    static std::string overlayname2 = randomisim(12);
    return overlayname2;
}

/**
 * @brief 驱动名称管理命名空间
 * 
 * 提供驱动设备名称的生成和获取功能
 */
namespace DriverNames
{
    /**
     * @brief 生成随机驱动设备名称
     * @return std::string 格式为"\\.\\随机字符串"的驱动名称
     */
    inline std::string GenerateDriverName() {
        return std::string(skCrypt("\\.\\")) + randomisim(12);
    }
    
    /**
     * @brief 获取当前驱动设备名称
     * @return std::string& 驱动名称的引用
     */
    inline std::string& GetDriverName() {
        static std::string driverName = std::string(skCrypt("\\.\ViNmuk1BrLnJ"));
        return driverName;
    }
}

/**
 * @brief 获取驱动名称字符串
 * @return std::string& 驱动名称的静态引用
 */
inline std::string& GetDriverNameStr()
{
    static std::string drivername = DriverNames::GetDriverName();
    return drivername;
}

#pragma pack(push, 1)

/**
 * @brief 内存读写请求结构体
 * 
 * 用于与内核驱动通信时传递内存读写参数
 */
typedef struct _read {
    ULONGLONG address;
    ULONGLONG buffer;
    INT32 process_id;
    BOOLEAN write;
    PVOID fake;
    ULONGLONG size;
} readstr, * readw;

/**
 * @brief 基址查询请求结构体
 * 
 * 用于与内核驱动通信时传递进程ID并接收模块基址
 */
typedef struct _ba {
    ULONGLONG* address;
    INT32 process_id;
} ba, * pba;

#pragma pack(pop)

/**
 * @brief 内存操作命名空间
 * 
 * 封装所有与内核驱动交互的内存操作函数
 */
namespace mem {
    inline HANDLE driver_handle = INVALID_HANDLE_VALUE;
    inline INT32 process_id = 0;

    /**
     * @brief 错误码枚举
     * 
     * 定义内存操作可能返回的各种错误状态
     */
    enum ErrorCode {
        ERROR_SUCCESS = 0,
        ERROR_INVALID_PARAMETER = 1,
        ERROR_DRIVER_NOT_FOUND = 2,
        ERROR_PROCESS_NOT_FOUND = 3,
        ERROR_MEMORY_ACCESS = 4,
        ERROR_UNKNOWN = 5
    };

    /**
     * @brief 验证用户模式地址有效性
     * 
     * @param address 待验证的地址
     * @return true 地址在有效的用户模式范围内
     * @return false 地址无效或超出用户模式范围
     */
    inline bool IsValidUserAddress(uintptr_t address) {
        if (address == 0) return false;
        if (address < DriverConfig::MIN_VALID_ADDRESS) return false;
        if (address > DriverConfig::MAX_USER_ADDRESS) return false;
        return true;
    }

    /**
     * @brief 验证内核模式地址有效性
     * 
     * @param address 待验证的地址
     * @return true 地址在内核空间范围内
     * @return false 地址不在内核空间
     */
    inline bool IsValidKernelAddress(uintptr_t address) {
        if (address == 0) return false;
        if (address >= DriverConfig::KERNEL_SPACE_START) return true;
        return false;
    }

    /**
     * @brief 查找并打开驱动设备
     * 
     * 尝试打开内核驱动设备句柄，用于后续的内存操作
     * 
     * @return ErrorCode 操作结果，SUCCESS表示成功
     */
    ErrorCode find_driver() {
        std::lock_guard<std::mutex> lock(DriverDetail::g_driverMutex);
        
        if (driver_handle != INVALID_HANDLE_VALUE) {
            g_logger.debug("Driver already open");
            return ERROR_SUCCESS;
        }
        
        CA2W unicodeStr(GetDriverNameStr().c_str());
        driver_handle = CreateFileW(unicodeStr, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);

        if (!driver_handle || (driver_handle == INVALID_HANDLE_VALUE)) {
            g_logger.error("Failed to open driver");
            return ERROR_DRIVER_NOT_FOUND;
        }

        g_logger.debug("Driver opened successfully");
        return ERROR_SUCCESS;
    }

    /**
     * @brief 关闭驱动设备句柄
     */
    void close_driver() {
        std::lock_guard<std::mutex> lock(DriverDetail::g_driverMutex);
        
        if (driver_handle && driver_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(driver_handle);
            driver_handle = INVALID_HANDLE_VALUE;
            g_logger.debug("Driver closed");
        }
    }

    /**
     * @brief 向目标进程写入内存
     * 
     * @param address 目标地址
     * @param buffer 数据缓冲区
     * @param size 写入大小
     * @return ErrorCode 操作结果
     */
    ErrorCode write_the_memory(PVOID address, PVOID buffer, DWORD size) {
        if (!address || !buffer || size == 0) {
            g_logger.error("Invalid parameters for write_the_memory");
            return ERROR_INVALID_PARAMETER;
        }
        
        if (!IsValidUserAddress((uintptr_t)address)) {
            g_logger.error("Invalid address for write_the_memory");
            return ERROR_INVALID_PARAMETER;
        }
        
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for write_the_memory");
            return ERROR_DRIVER_NOT_FOUND;
        }
        
        _read arguments = { 0 };

        arguments.address = (ULONGLONG)address;
        arguments.buffer = (ULONGLONG)buffer;
        arguments.size = size;
        arguments.process_id = process_id;
        arguments.write = TRUE;

        DWORD bytesReturned = 0;
        if (!DeviceIoControl(driver_handle, readio, &arguments, sizeof(arguments), nullptr, 0, &bytesReturned, NULL)) {
            g_logger.error("Failed to write memory");
            return ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Write operation completed");
        return ERROR_SUCCESS;
    }

    /**
     * @brief 从目标进程读取物理内存
     * 
     * @param address 目标地址
     * @param buffer 接收缓冲区
     * @param size 读取大小
     * @return ErrorCode 操作结果
     */
    ErrorCode read_physical(PVOID address, PVOID buffer, DWORD size) {
        if (!address || !buffer || size == 0) {
            g_logger.error("Invalid parameters for read_physical");
            return ERROR_INVALID_PARAMETER;
        }
        
        if (!IsValidUserAddress((uintptr_t)address)) {
            g_logger.error("Invalid address for read_physical");
            return ERROR_INVALID_PARAMETER;
        }
        
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for read_physical");
            return ERROR_DRIVER_NOT_FOUND;
        }
        
        _read arguments = { 0 };

        arguments.address = (ULONGLONG)address;
        arguments.buffer = (ULONGLONG)buffer;
        arguments.size = size;
        arguments.process_id = process_id;
        arguments.write = FALSE;

        DWORD bytesReturned = 0;
        if (!DeviceIoControl(driver_handle, readio, &arguments, sizeof(arguments), nullptr, 0, &bytesReturned, NULL)) {
            g_logger.error("Failed to read memory");
            return ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Read operation completed");
        return ERROR_SUCCESS;
    }
    
    /**
     * @brief 查找目标进程的模块基址
     * 
     * 通过驱动获取目标进程的主模块基址
     * 
     * @return ErrorCode 操作结果
     */
    ErrorCode find_image() {
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for find_image");
            return ERROR_DRIVER_NOT_FOUND;
        }
        
        if (process_id == 0) {
            g_logger.error("Invalid process ID for find_image");
            return ERROR_PROCESS_NOT_FOUND;
        }
        
        _ba arguments = { 0 };

        arguments.process_id = process_id;
        arguments.address = (ULONGLONG*)&virtualbase;

        DWORD bytesReturned = 0;
        if (!DeviceIoControl(driver_handle, baseadress, &arguments, sizeof(arguments), nullptr, 0, &bytesReturned, NULL)) {
            g_logger.error("Failed to find image base");
            return ERROR_MEMORY_ACCESS;
        }
        
        if (virtualbase == 0) {
            g_logger.error("Invalid image base returned");
            return ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Image base found");
        return ERROR_SUCCESS;
    }

    /**
     * @brief 根据进程名查找进程ID
     * 
     * @param process_name 进程名称
     * @param out_process_id 输出参数，找到的进程ID
     * @return ErrorCode 操作结果
     */
    ErrorCode find_process(LPCTSTR process_name, INT32& out_process_id) {
        if (!process_name || process_name[0] == '\0') {
            g_logger.error("Invalid process name");
            return ERROR_INVALID_PARAMETER;
        }
        
        PROCESSENTRY32 pt;
        HANDLE hsnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hsnap == INVALID_HANDLE_VALUE) {
            g_logger.error("Failed to create snapshot");
            return ERROR_UNKNOWN;
        }
        
        pt.dwSize = sizeof(PROCESSENTRY32);
        bool found = false;
        if (Process32First(hsnap, &pt)) {
            do {
                if (!lstrcmpi(pt.szExeFile, process_name)) {
                    process_id = pt.th32ProcessID;
                    out_process_id = pt.th32ProcessID;
                    found = true;
                    break;
                }
            } while (Process32Next(hsnap, &pt));
        }
        CloseHandle(hsnap);

        if (found) {
            g_logger.debug("Process found");
            return ERROR_SUCCESS;
        }

        g_logger.error("Process not found");
        return ERROR_PROCESS_NOT_FOUND;
    }
    
    /**
     * @brief 根据进程名查找进程ID（简化版本）
     * 
     * @param process_name 进程名称
     * @return INT32 找到的进程ID，未找到返回0
     */
    INT32 find_process(LPCTSTR process_name) {
        INT32 pid = 0;
        if (find_process(process_name, pid) == ERROR_SUCCESS) {
            return pid;
        }
        return 0;
    }
}

/**
 * @brief 读取保护区域内存
 * 
 * 用于读取Windows保护池（Guarded Pool）中的内存数据
 * 
 * @tparam T 数据类型
 * @param src 源地址
 * @param size 读取大小
 * @param error 错误码输出参数
 * @return T 读取的数据
 */
template <typename T>
T readguarded(uintptr_t src, size_t size, mem::ErrorCode* error)
{
    if (src == 0 || size == 0) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(src)) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    T buffer{};
    mem::ErrorCode readError = mem::read_physical((PVOID)src, &buffer, sizeof(T));
    if (readError != mem::ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }
    
    if (virtualaddy == 0) {
        if (error) *error = mem::ERROR_MEMORY_ACCESS;
        g_logger.error("Virtualaddy is zero in readguarded");
        return T{};
    }
    
    uintptr_t val = virtualaddy + (*(uintptr_t*)&buffer & 0xFFFFFF);
    if (error) *error = mem::ERROR_SUCCESS;
    return *(T*)&val;
}

/**
 * @brief 读取保护区域内存（简化版本）
 * 
 * @tparam T 数据类型
 * @param src 源地址
 * @param size 读取大小，默认为sizeof(T)
 * @return T 读取的数据
 */
template <typename T>
T readguarded(uintptr_t src, size_t size = sizeof(T))
{
    return readguarded<T>(src, size, nullptr);
}

/**
 * @brief 读取内存（带错误码）
 * 
 * @tparam T 数据类型
 * @param address 目标地址
 * @param error 错误码输出参数
 * @return T 读取的数据
 */
template <typename T>
T readv(uint64_t address, mem::ErrorCode* error) {
    if (address == 0) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(address)) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    T buffer{};
    mem::ErrorCode readError = mem::read_physical((PVOID)address, &buffer, sizeof(T));
    if (readError != mem::ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }
    if (error) *error = mem::ERROR_SUCCESS;
    return buffer;
}

/**
 * @brief 读取内存（简化版本）
 * 
 * @tparam T 数据类型
 * @param address 目标地址
 * @return T 读取的数据
 */
template <typename T>
T readv(uint64_t address) {
    return readv<T>(address, nullptr);
}

/**
 * @brief 判断地址是否位于保护区域
 * 
 * @param pointer 待检测的指针地址
 * @return true 地址在保护区域内
 * @return false 地址不在保护区域
 */
static bool isguarded(uintptr_t pointer)
{
    static constexpr uintptr_t filter = 0xFFFFFFF000000000;
    uintptr_t result = pointer & filter;
    return result == 0x8000000000 || result == 0x10000000000;
}

/**
 * @brief 向目标地址写入数据（带错误码）
 * 
 * @tparam T 数据类型
 * @param address 目标地址
 * @param buffer 要写入的数据
 * @param error 错误码输出参数
 * @return T 写入的数据
 */
template <typename T>
T write(uint64_t address, T buffer, mem::ErrorCode* error) {
    if (address == 0) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return buffer;
    }
    
    if (!mem::IsValidUserAddress(address)) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return buffer;
    }
    
    mem::ErrorCode writeError = mem::write_the_memory((PVOID)address, &buffer, sizeof(T));
    if (writeError != mem::ERROR_SUCCESS) {
        if (error) *error = writeError;
        return buffer;
    }
    if (error) *error = mem::ERROR_SUCCESS;
    return buffer;
}

/**
 * @brief 向目标地址写入数据（简化版本）
 * 
 * @tparam T 数据类型
 * @param address 目标地址
 * @param buffer 要写入的数据
 * @return T 写入的数据
 */
template <typename T>
T write(uint64_t address, T buffer) {
    return write<T>(address, buffer, nullptr);
}

/**
 * @brief 智能读取内存
 * 
 * 自动检测目标地址是否位于保护区域，并选择相应的读取方式
 * 
 * @tparam T 数据类型
 * @param src 源地址
 * @param error 错误码输出参数
 * @return T 读取的数据
 */
template <typename T>
T read(uint64_t src, mem::ErrorCode* error)
{
    if (src == 0) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(src)) {
        if (error) *error = mem::ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    mem::ErrorCode readError;
    T buffer = readv< T >(src, &readError);
    if (readError != mem::ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }

    if (isguarded((uintptr_t)readv< uintptr_t >(src))) {
        T guardedBuffer = readguarded< T >(src, sizeof(T), &readError);
        if (readError != mem::ERROR_SUCCESS) {
            if (error) *error = readError;
            return T{};
        }
        if (error) *error = mem::ERROR_SUCCESS;
        return guardedBuffer;
    }

    if (error) *error = mem::ERROR_SUCCESS;
    return buffer;
}

/**
 * @brief 智能读取内存（简化版本）
 * 
 * @tparam T 数据类型
 * @param src 源地址
 * @return T 读取的数据
 */
template <typename T>
T read(uint64_t src)
{
    return read<T>(src, nullptr);
}

/**
 * @brief 系统大池条目结构体
 * 
 * 用于存储系统大池分配信息
 */
typedef struct _SYSTEM_BIGPOOL_ENTRY
{
    union {
        PVOID VirtualAddress;
        ULONG_PTR NonPaged : 1;
    };
    ULONG_PTR SizeInBytes;
    union {
        UCHAR Tag[4];
        ULONG TagUlong;
    };
} SYSTEM_BIGPOOL_ENTRY, * PSYSTEM_BIGPOOL_ENTRY;

/**
 * @brief 系统大池信息结构体
 * 
 * 包含系统大池分配的完整信息
 */
typedef struct _SYSTEM_BIGPOOL_INFORMATION {
    ULONG Count;
    SYSTEM_BIGPOOL_ENTRY AllocatedInfo[ANYSIZE_ARRAY];
} SYSTEM_BIGPOOL_INFORMATION, * PSYSTEM_BIGPOOL_INFORMATION;

/**
 * @brief 系统信息类枚举
 */
typedef enum _SSYSTEM_INFORMATION_CLASS {
    SystemBigPoolInformation = 0x42
} SSYSTEM_INFORMATION_CLASS;

/**
 * @brief NtQuerySystemInformation函数指针类型
 */
typedef NTSTATUS(WINAPI* pNtQuerySystemInformation)(
    IN _SSYSTEM_INFORMATION_CLASS SystemInformationClass,
    OUT PVOID                   SystemInformation,
    IN ULONG                    SystemInformationLength,
    OUT PULONG                  ReturnLength
    );

/**
 * @brief 查询系统大池信息
 * 
 * 通过NtQuerySystemInformation获取系统大池分配信息
 * 
 * @return PSYSTEM_BIGPOOL_INFORMATION 系统大池信息指针，失败返回nullptr
 */
inline auto query_bigpools() -> PSYSTEM_BIGPOOL_INFORMATION
{
    static const pNtQuerySystemInformation NtQuerySystemInformation =
        (pNtQuerySystemInformation)GetProcAddress(GetModuleHandleA(skCrypt("ntdll.dll")), skCrypt("NtQuerySystemInformation"));

    if (!NtQuerySystemInformation) {
        g_logger.error("Failed to get NtQuerySystemInformation");
        return nullptr;
    }

    DWORD length = 0;
    LPVOID heap = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0xFF);
    if (!heap) {
        g_logger.error("Failed to allocate initial heap");
        return nullptr;
    }
    
    NTSTATUS ntLastStatus = NtQuerySystemInformation(SystemBigPoolInformation, heap, 0x30, &length);
    if (length == 0) {
        g_logger.error("Failed to get required buffer size");
        HeapFree(GetProcessHeap(), 0, heap);
        return nullptr;
    }
    
    LPVOID newHeap = HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, heap, length + 0x1F);
    if (!newHeap) {
        g_logger.error("Failed to reallocate heap for system information");
        HeapFree(GetProcessHeap(), 0, heap);
        return nullptr;
    }
    heap = newHeap;
    
    DWORD size = length;
    ntLastStatus = NtQuerySystemInformation(SystemBigPoolInformation, heap, size, &length);
    if (!NT_SUCCESS(ntLastStatus)) {
        g_logger.error("Failed to query system information");
        HeapFree(GetProcessHeap(), 0, heap);
        return nullptr;
    }

    return reinterpret_cast<PSYSTEM_BIGPOOL_INFORMATION>(heap);
}

/**
 * @brief 检索保护区域基址
 * 
 * 通过查询系统大池信息，查找特定标签的保护区域基址
 * 
 * @return uintptr_t 保护区域基址，未找到返回0
 */
inline auto retrieve_guarded() -> uintptr_t
{
    PSYSTEM_BIGPOOL_INFORMATION pool_information = query_bigpools();
    uintptr_t guarded = 0;

    if (pool_information)
    {
        auto count = pool_information->Count;
        for (auto i = 0ul; i < count; i++)
        {
            SYSTEM_BIGPOOL_ENTRY* allocation_entry = &pool_information->AllocatedInfo[i];
            const auto virtual_address = (PVOID)((uintptr_t)allocation_entry->VirtualAddress & ~1ull);
            if (allocation_entry->NonPaged && allocation_entry->SizeInBytes == DriverConfig::GUARDED_REGION_SIZE)
                if (guarded == 0 && allocation_entry->TagUlong == DriverConfig::POOL_TAG_CONT) {
                    guarded = reinterpret_cast<uintptr_t>(virtual_address);
                    g_logger.debug("Found guarded pointer base");
                }
        }
        HeapFree(GetProcessHeap(), 0, pool_information);
    }

    if (guarded == 0) {
        g_logger.error("Failed to find guarded pointer base");
    }

    return guarded;
}
