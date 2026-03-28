#pragma once
#include <Windows.h>
#include <string>

/**
 * @brief 工具函数命名空间
 * 
 * 提供各种通用工具函数，包括：
 * - 内存操作
 * - 特征码搜索
 * - 文件操作
 * - 内核模块查询
 */
namespace utils
{
	/**
	 * @brief 获取系统临时目录路径
	 * 
	 * @return std::wstring 临时目录的完整路径
	 */
	std::wstring GetFullTempPath();

	/**
	 * @brief 从内存创建文件
	 * 
	 * 将内存数据写入到指定路径的文件中
	 * 
	 * @param desired_path 目标文件路径
	 * @param address 内存数据起始地址
	 * @param size 数据大小
	 * @return true 创建成功
	 * @return false 创建失败
	 */
	bool CreateFileFromMemory(const std::wstring& desired_path, const char* address, size_t size);

	/**
	 * @brief 获取内核模块地址
	 * 
	 * 通过NtQuerySystemInformation获取指定内核模块的基地址
	 * 
	 * @param module_name 模块名称(如"ntoskrnl.exe")
	 * @return uintptr_t 模块基地址，未找到返回0
	 */
	uintptr_t GetKernelModuleAddress(const std::string& module_name);

	/**
	 * @brief 搜索特征码
	 * 
	 * 在指定内存范围内搜索特征码模式
	 * 
	 * @param base_address 搜索起始地址
	 * @param size 搜索范围大小
	 * @param pattern 特征码字节序列
	 * @param mask 掩码字符串('x'=匹配,'?'=忽略)
	 * @return uintptr_t 找到的地址，未找到返回0
	 */
	uintptr_t FindPattern(uintptr_t base_address, uintptr_t size, BYTE* pattern, const char* mask);

	/**
	 * @brief 查找PE文件节区
	 * 
	 * 在PE文件中查找指定名称的节区
	 * 
	 * @param section_name 节区名称
	 * @param module_ptr 模块基地址
	 * @param size 输出参数，节区大小
	 * @return PVOID 节区地址，未找到返回nullptr
	 */
	PVOID FindSection(const char* section_name, uintptr_t module_ptr, PULONG size);

	/**
	 * @brief 获取进程ID
	 * 
	 * 根据进程名获取进程ID
	 * 
	 * @param process_name 进程名称
	 * @return uint32_t 进程ID，未找到返回0
	 */
	uint32_t GetProcessId(const std::wstring& process_name);
}

#ifndef DISABLE_OUTPUT
#define kdmLog(x) std::wcout << x
#else
#define kdmLog(x)
#endif
