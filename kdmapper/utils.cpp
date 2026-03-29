#include "utils.hpp"
#include "nt.hpp"
#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <memory>

/**
 * @brief 获取系统临时目录路径
 * 
 * @return std::wstring 临时目录的完整路径
 */
std::wstring utils::GetFullTempPath()
{
	wchar_t temp_path[MAX_PATH] = { 0 };

	if (!GetTempPathW(MAX_PATH, temp_path))
	{
		kdmLog(L"[-] Failed to get temp path" << std::endl);
		return L"";
	}

	return std::wstring(temp_path);
}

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
bool utils::CreateFileFromMemory(const std::wstring& desired_path, const char* address, size_t size)
{
	std::ofstream file_ofstream(desired_path, std::ios_base::out | std::ios_base::binary);

	if (!file_ofstream.is_open())
	{
		kdmLog(L"[-] Failed to create file: " << desired_path << std::endl);
		return false;
	}

	if (!file_ofstream.write(address, size))
	{
		file_ofstream.close();
		kdmLog(L"[-] Failed to write to file: " << desired_path << std::endl);
		return false;
	}

	file_ofstream.close();
	return true;
}

/**
 * @brief 获取内核模块地址
 * 
 * 通过NtQuerySystemInformation获取指定内核模块的基地址
 * 
 * @param module_name 模块名称(如"ntoskrnl.exe")
 * @return uintptr_t 模块基地址，未找到返回0
 */
uintptr_t utils::GetKernelModuleAddress(const std::string& module_name)
{
	HMODULE ntdll = GetModuleHandleA("ntdll.dll");

	if (!ntdll)
	{
		kdmLog(L"[-] Failed to get ntdll.dll handle" << std::endl);
		return 0;
	}

	if (!nt::NtQuerySystemInformation)
	{
		nt::NtQuerySystemInformation = reinterpret_cast<nt::pNtQuerySystemInformation>(GetProcAddress(ntdll, "NtQuerySystemInformation"));

		if (!nt::NtQuerySystemInformation)
		{
			kdmLog(L"[-] Failed to get NtQuerySystemInformation address" << std::endl);
			return 0;
		}
	}

	ULONG size = 0;

	nt::NtQuerySystemInformation(nt::SystemModuleInformation, nullptr, 0, &size);

	if (!size)
	{
		kdmLog(L"[-] Failed to get system module information size" << std::endl);
		return 0;
	}

	const auto buffer = std::make_unique<char[]>(size);

	if (!buffer)
	{
		kdmLog(L"[-] Failed to allocate buffer for system module information" << std::endl);
		return 0;
	}

	const auto status = nt::NtQuerySystemInformation(nt::SystemModuleInformation, buffer.get(), size, &size);

	if (!NT_SUCCESS(status))
	{
		kdmLog(L"[-] Failed to query system module information: " << std::hex << status << std::endl);
		return 0;
	}

	const auto modules = reinterpret_cast<nt::PSYSTEM_MODULE_INFORMATION>(buffer.get());

	for (ULONG i = 0; i < modules->Count; ++i)
	{
		const auto module = &modules->Module[i];

		std::string current_module_name = reinterpret_cast<char*>(module->FullPathName + module->OffsetToFileName);

		if (!_stricmp(current_module_name.c_str(), module_name.c_str()))
		{
			return reinterpret_cast<uintptr_t>(module->ImageBase);
		}
	}

	return 0;
}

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
uintptr_t utils::FindPattern(uintptr_t base_address, uintptr_t size, BYTE* pattern, const char* mask)
{
	const auto pattern_length = strlen(mask);

	for (uintptr_t i = 0; i < size - pattern_length; ++i)
	{
		bool found = true;

		for (uintptr_t j = 0; j < pattern_length; ++j)
		{
			if (mask[j] == 'x' && pattern[j] != *reinterpret_cast<BYTE*>(base_address + i + j))
			{
				found = false;
				break;
			}
		}

		if (found)
		{
			return base_address + i;
		}
	}

	return 0;
}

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
PVOID utils::FindSection(const char* section_name, uintptr_t module_ptr, PULONG size)
{
	const auto dos_header = reinterpret_cast<PIMAGE_DOS_HEADER>(module_ptr);

	if (dos_header->e_magic != IMAGE_DOS_SIGNATURE)
		return nullptr;

	const auto nt_headers = reinterpret_cast<PIMAGE_NT_HEADERS64>(module_ptr + dos_header->e_lfanew);

	if (nt_headers->Signature != IMAGE_NT_SIGNATURE)
		return nullptr;

	const auto section_header = IMAGE_FIRST_SECTION(nt_headers);

	for (WORD i = 0; i < nt_headers->FileHeader.NumberOfSections; ++i)
	{
		if (!strcmp(reinterpret_cast<const char*>(section_header[i].Name), section_name))
		{
			if (size)
				*size = section_header[i].Misc.VirtualSize;

			return reinterpret_cast<PVOID>(module_ptr + section_header[i].VirtualAddress);
		}
	}

	return nullptr;
}

/**
 * @brief 获取进程ID
 * 
 * 根据进程名获取进程ID
 * 
 * @param process_name 进程名称
 * @return uint32_t 进程ID，未找到返回0
 */
uint32_t utils::GetProcessId(const std::wstring& process_name)
{
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

	if (snapshot == INVALID_HANDLE_VALUE)
	{
		kdmLog(L"[-] Failed to create process snapshot" << std::endl);
		return 0;
	}

	PROCESSENTRY32W process_entry = { 0 };
	process_entry.dwSize = sizeof(PROCESSENTRY32W);

	if (!Process32FirstW(snapshot, &process_entry))
	{
		CloseHandle(snapshot);
		kdmLog(L"[-] Failed to get first process" << std::endl);
		return 0;
	}

	do
	{
		if (!_wcsicmp(process_entry.szExeFile, process_name.c_str()))
		{
			CloseHandle(snapshot);
			return process_entry.th32ProcessID;
		}
	} while (Process32NextW(snapshot, &process_entry));

	CloseHandle(snapshot);
	return 0;
}
