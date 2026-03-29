#pragma once
#include <Windows.h>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <string>
#include <sstream>
#include <iomanip>
#include <mutex>
#include <random>
#include <limits>
#include "../skStr.h"

#ifndef GUID_NULL
static const GUID GUID_NULL = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
#endif

#ifndef CLSID_StdGlobalInterfaceTable
DEFINE_GUID(CLSID_StdGlobalInterfaceTable, 0x00000323, 0x0000, 0x0000, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);
#endif

#include <atlbase.h>
#include <atlconv.h>

#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif

namespace DriverDetail
{
    inline std::mutex g_driverMutex;
    inline std::mutex g_logMutex;
}
inline std::string randomisim(size_t length = 12)
{
    static const std::string allowed_chars{ "0123456789abcdefghijklmnopqrstuvwxyzjklmnoprstuvqyzABCDEFGHIJKLMNOPRstUVYZ" };
    static thread_local std::default_random_engine randomEngine(std::random_device{}());
    static thread_local std::uniform_int_distribution<int> randomDistribution(0, allowed_chars.size() - 1);
    std::string id(length ? length : 12, '\0');
    for (size_t i = 0; i < length; i++) {
        id[i] = allowed_chars[randomDistribution(randomEngine)];
    }
    return id;
}
inline ptrdiff_t& GetVirtualAddy()
{
    static ptrdiff_t virtualaddy = 0;
    return virtualaddy;
}
inline ptrdiff_t& GetVirtualBase()
{
    static ptrdiff_t virtualbase = 0;
    return virtualbase;
}
#define virtualaddy GetVirtualAddy()
#define virtualbase GetVirtualBase()
namespace DriverConfig
{
    constexpr uintptr_t MIN_VALID_ADDRESS = 0x10000;
    constexpr uintptr_t MAX_USER_ADDRESS = 0x7FFFFFFFFFFF;
    constexpr uintptr_t KERNEL_SPACE_START = 0xFFFF800000000000;
    constexpr size_t GUARDED_REGION_SIZE = 0x200000;
    constexpr ULONG POOL_TAG_CONT = 'TnoC';
}
class Logger {
private:
    std::ofstream logFile;
    bool enabled;
    std::string logPath;
public:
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
    
    ~Logger() {
        if (enabled) {
            logInternal("Logger closed");
            logFile.close();
        }
        
        if (!logPath.empty()) {
            DeleteFileA(logPath.c_str());
        }
    }
    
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
    
    void log(const std::string& message, const std::string& level = "INFO") {
        std::lock_guard<std::mutex> lock(DriverDetail::g_logMutex);
        logInternal(message, level);
    }
    
    void info(const std::string& message) {
        log(message, "INFO");
    }
    
    void error(const std::string& message) {
        log(message, "ERROR");
    }
    
    void warning(const std::string& message) {
        log(message, "WARNING");
    }
    
    void debug(const std::string& message) {
        log(message, "DEBUG");
    }
    
    void disable() {
        enabled = false;
    }
};
inline Logger& GetGlobalLogger()
{
    static Logger g_logger;
    return g_logger;
}
#define g_logger GetGlobalLogger()
#define readio CTL_CODE(FILE_DEVICE_UNKNOWN, 0xa69aB5dE, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
#define baseadress CTL_CODE(FILE_DEVICE_UNKNOWN, 0xfA5b9b46, METHOD_BUFFERED, FILE_SPECIAL_ACCESS)
inline std::string& GetOverlayName()
{
    static std::string overlayname = randomisim(12);
    return overlayname;
}
inline std::string& GetOverlayName2()
{
    static std::string overlayname2 = randomisim(12);
    return overlayname2;
}
namespace DriverNames
{
    inline std::string GenerateDriverName() {
        return std::string(skCrypt("\\\\.\\")) + randomisim(12);
    }
    
    inline std::string& GetDriverName() {
        static std::string driverName = GenerateDriverName();
        return driverName;
    }
}
inline std::string& GetDriverNameStr()
{
    static std::string drivername = DriverNames::GetDriverName();
    return drivername;
}
#pragma pack(push, 1)
typedef struct _read {
    ULONGLONG address;
    ULONGLONG buffer;
    INT32 process_id;
    BOOLEAN write;
    PVOID fake;
    ULONGLONG size;
} readstr, * readw;
#pragma pack(pop)
typedef struct _ba {
    ULONGLONG* address;
    INT32 process_id;
} ba, * pba;
namespace mem {
    inline HANDLE driver_handle = INVALID_HANDLE_VALUE;
    inline INT32 process_id = 0;
    enum ErrorCode {
        MEM_ERROR_SUCCESS = 0,
        MEM_ERROR_INVALID_PARAMETER = 1,
        MEM_ERROR_DRIVER_NOT_FOUND = 2,
        MEM_ERROR_PROCESS_NOT_FOUND = 3,
        MEM_ERROR_MEMORY_ACCESS = 4,
        MEM_ERROR_UNKNOWN = 5
    };
    inline bool IsValidUserAddress(uintptr_t address) {
        if (address == 0) return false;
        if (address < DriverConfig::MIN_VALID_ADDRESS) return false;
        if (address > DriverConfig::MAX_USER_ADDRESS) return false;
        return true;
    }
    inline bool IsValidKernelAddress(uintptr_t address) {
        if (address == 0) return false;
        if (address >= DriverConfig::KERNEL_SPACE_START) return true;
        return false;
    }
    ErrorCode find_driver() {
        std::lock_guard<std::mutex> lock(DriverDetail::g_driverMutex);
        
        if (driver_handle != INVALID_HANDLE_VALUE) {
            g_logger.debug("Driver already open");
            return MEM_ERROR_SUCCESS;
        }
        
        CA2W unicodeStr(GetDriverNameStr().c_str());
        driver_handle = CreateFileW(unicodeStr, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);

        if (!driver_handle || (driver_handle == INVALID_HANDLE_VALUE)) {
            g_logger.error("Failed to open driver");
            return MEM_ERROR_DRIVER_NOT_FOUND;
        }
        g_logger.debug("Driver opened successfully");
        return MEM_ERROR_SUCCESS;
    }
    void close_driver() {
        std::lock_guard<std::mutex> lock(DriverDetail::g_driverMutex);
        
        if (driver_handle && driver_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(driver_handle);
            driver_handle = INVALID_HANDLE_VALUE;
            g_logger.debug("Driver closed");
        }
    }
    ErrorCode write_the_memory(PVOID address, PVOID buffer, DWORD size) {
        if (!address || !buffer || size == 0) {
            g_logger.error("Invalid parameters for write_the_memory");
            return MEM_ERROR_INVALID_PARAMETER;
        }
        
        if (!IsValidUserAddress((uintptr_t)address)) {
            g_logger.error("Invalid address for write_the_memory");
            return MEM_ERROR_INVALID_PARAMETER;
        }
        
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for write_the_memory");
            return MEM_ERROR_DRIVER_NOT_FOUND;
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
            return MEM_ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Write operation completed");
        return MEM_ERROR_SUCCESS;
    }
    ErrorCode read_physical(PVOID address, PVOID buffer, DWORD size) {
        if (!address || !buffer || size == 0) {
            g_logger.error("Invalid parameters for read_physical");
            return MEM_ERROR_INVALID_PARAMETER;
        }
        
        if (!IsValidUserAddress((uintptr_t)address)) {
            g_logger.error("Invalid address for read_physical");
            return MEM_ERROR_INVALID_PARAMETER;
        }
        
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for read_physical");
            return MEM_ERROR_DRIVER_NOT_FOUND;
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
            return MEM_ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Read operation completed");
        return MEM_ERROR_SUCCESS;
    }
    
    ErrorCode find_image() {
        if (driver_handle == INVALID_HANDLE_VALUE) {
            g_logger.error("Driver not open for find_image");
            return MEM_ERROR_DRIVER_NOT_FOUND;
        }
        
        if (process_id == 0) {
            g_logger.error("Invalid process ID for find_image");
            return MEM_ERROR_PROCESS_NOT_FOUND;
        }
        
        _ba arguments = { 0 };
        arguments.process_id = process_id;
        arguments.address = (ULONGLONG*)&virtualbase;
        DWORD bytesReturned = 0;
        if (!DeviceIoControl(driver_handle, baseadress, &arguments, sizeof(arguments), nullptr, 0, &bytesReturned, NULL)) {
            g_logger.error("Failed to find image base");
            return MEM_ERROR_MEMORY_ACCESS;
        }
        
        if (virtualbase == 0) {
            g_logger.error("Invalid image base returned");
            return MEM_ERROR_MEMORY_ACCESS;
        }
        
        g_logger.debug("Image base found");
        return MEM_ERROR_SUCCESS;
    }
    ErrorCode find_process(LPCTSTR process_name, INT32& out_process_id) {
        if (!process_name || process_name[0] == '\0') {
            g_logger.error("Invalid process name");
            return MEM_ERROR_INVALID_PARAMETER;
        }
        
        PROCESSENTRY32 pt;
        HANDLE hsnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hsnap == INVALID_HANDLE_VALUE) {
            g_logger.error("Failed to create snapshot");
            return MEM_ERROR_UNKNOWN;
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
            return MEM_ERROR_SUCCESS;
        }
        g_logger.error("Process not found");
        return MEM_ERROR_PROCESS_NOT_FOUND;
    }
    
    INT32 find_process(LPCTSTR process_name) {
        INT32 pid = 0;
        if (find_process(process_name, pid) == MEM_ERROR_SUCCESS) {
            return pid;
        }
        return 0;
    }
}
template <typename T>
T readguarded(uintptr_t src, size_t size, mem::ErrorCode* error)
{
    if (src == 0 || size == 0) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(src)) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    T buffer{};
    mem::ErrorCode readError = mem::read_physical((PVOID)src, &buffer, sizeof(T));
    if (readError != mem::MEM_ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }
    
    if (virtualaddy == 0) {
        if (error) *error = mem::MEM_ERROR_MEMORY_ACCESS;
        g_logger.error("Virtualaddy is zero in readguarded");
        return T{};
    }
    
    // FIX: 【未定义行为-违反严格别名规则】使用memcpy替代类型双关
    uintptr_t rawBuffer = 0;
    std::memcpy(&rawBuffer, &buffer, sizeof(uintptr_t));
    uintptr_t val = virtualaddy + (rawBuffer & 0xFFFFFF);
    
    T result{};
    std::memcpy(&result, &val, sizeof(T));
    
    if (error) *error = mem::MEM_ERROR_SUCCESS;
    return result;
}
template <typename T>
T readguarded(uintptr_t src, size_t size = sizeof(T))
{
    return readguarded<T>(src, size, nullptr);
}
template <typename T>
T readv(uint64_t address, mem::ErrorCode* error) {
    if (address == 0) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(address)) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    T buffer{};
    mem::ErrorCode readError = mem::read_physical((PVOID)address, &buffer, sizeof(T));
    if (readError != mem::MEM_ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }
    if (error) *error = mem::MEM_ERROR_SUCCESS;
    return buffer;
}
template <typename T>
T readv(uint64_t address) {
    return readv<T>(address, nullptr);
}
static bool isguarded(uintptr_t pointer)
{
    static constexpr uintptr_t filter = 0xFFFFFFF000000000;
    uintptr_t result = pointer & filter;
    return result == 0x8000000000 || result == 0x10000000000;
}
template <typename T>
T write(uint64_t address, T buffer, mem::ErrorCode* error) {
    if (address == 0) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return buffer;
    }
    
    if (!mem::IsValidUserAddress(address)) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return buffer;
    }
    
    mem::ErrorCode writeError = mem::write_the_memory((PVOID)address, &buffer, sizeof(T));
    if (writeError != mem::MEM_ERROR_SUCCESS) {
        if (error) *error = writeError;
        return buffer;
    }
    if (error) *error = mem::MEM_ERROR_SUCCESS;
    return buffer;
}
template <typename T>
T write(uint64_t address, T buffer) {
    return write<T>(address, buffer, nullptr);
}
template <typename T>
T read(uint64_t src, mem::ErrorCode* error)
{
    if (src == 0) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    if (!mem::IsValidUserAddress(src)) {
        if (error) *error = mem::MEM_ERROR_INVALID_PARAMETER;
        return T{};
    }
    
    mem::ErrorCode readError;
    T buffer = readv< T >(src, &readError);
    if (readError != mem::MEM_ERROR_SUCCESS) {
        if (error) *error = readError;
        return T{};
    }
    if (isguarded((uintptr_t)readv< uintptr_t >(src))) {
        T guardedBuffer = readguarded< T >(src, sizeof(T), &readError);
        if (readError != mem::MEM_ERROR_SUCCESS) {
            if (error) *error = readError;
            return T{};
        }
        if (error) *error = mem::MEM_ERROR_SUCCESS;
        return guardedBuffer;
    }
    if (error) *error = mem::MEM_ERROR_SUCCESS;
    return buffer;
}
template <typename T>
T read(uint64_t src)
{
    return read<T>(src, nullptr);
}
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
typedef struct _SYSTEM_BIGPOOL_INFORMATION {
    ULONG Count;
    SYSTEM_BIGPOOL_ENTRY AllocatedInfo[ANYSIZE_ARRAY];
} SYSTEM_BIGPOOL_INFORMATION, * PSYSTEM_BIGPOOL_INFORMATION;
typedef enum _SSYSTEM_INFORMATION_CLASS {
    SystemBigPoolInformation = 0x42
} SSYSTEM_INFORMATION_CLASS;

typedef NTSTATUS(WINAPI* pNtQuerySystemInformation)(
    SSYSTEM_INFORMATION_CLASS SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength,
    PULONG ReturnLength
    );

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
