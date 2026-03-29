#include "kdmapper.hpp"
#include <Windows.h>
#include <iostream>

#include "utils.hpp"
#include "intel_driver.hpp"
#include "nt.hpp"
#include "portable_executable.hpp"

/**
 * @brief 根据基址偏移重定位镜像
 * 
 * 遍历所有重定位条目，根据加载地址与首选地址的差值进行重定位
 * 仅处理64位重定位类型(IMAGE_REL_BASED_DIR64)
 * 
 * @param relocs 重定位信息向量
 * @param delta 基址偏移量(实际地址 - 首选地址)
 */
static void RelocateImageByDelta(portable_executable::vec_relocs relocs, const ULONG64 delta) {
	for (const auto& current_reloc : relocs) {
		for (auto i = 0u; i < current_reloc.count; ++i) {
			const uint16_t type = current_reloc.item[i] >> 12;
			const uint16_t offset = current_reloc.item[i] & 0xFFF;

			if (type == IMAGE_REL_BASED_DIR64)
				*reinterpret_cast<ULONG64*>(current_reloc.address + offset) += delta;
		}
	}
}

/**
 * @brief 修复安全Cookie
 * 
 * 修复驱动程序的栈保护Cookie(GS Cookie)
 * 如果驱动编译时启用了/GS选项，需要修复SecurityCookie
 * 否则驱动运行时会产生栈检查异常
 * 
 * @param local_image 本地镜像地址
 * @param kernel_image_base 内核镜像基地址
 * @return true 修复成功或无需修复
 * @return false 修复失败
 */
static bool FixSecurityCookie(void* local_image, ULONG64 kernel_image_base)
{
	auto headers = portable_executable::GetNtHeaders(local_image);
	if (!headers)
		return false;

	auto load_config_directory = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG].VirtualAddress;
	if (!load_config_directory)
	{
		kdmLog(L"[+] 未找到加载配置目录，可能未定义StackCookie，跳过Cookie修复" << std::endl);
		return true;
	}

	auto load_config_struct = (PIMAGE_LOAD_CONFIG_DIRECTORY)((uintptr_t)local_image + load_config_directory);
	auto stack_cookie = load_config_struct->SecurityCookie;
	if (!stack_cookie)
	{
		kdmLog(L"[+] 未定义StackCookie，跳过Cookie修复" << std::endl);
		return true;
	}

	stack_cookie = stack_cookie - (uintptr_t)kernel_image_base + (uintptr_t)local_image;

	if (*(uintptr_t*)(stack_cookie) != 0x2B992DDFA232) {
		kdmLog(L"[-] StackCookie已被修复？这可能是个错误" << std::endl);
		return false;
	}

	kdmLog(L"[+] 正在修复栈Cookie" << std::endl);

	auto new_cookie = 0x2B992DDFA232 ^ GetCurrentProcessId() ^ GetCurrentThreadId();
	if (new_cookie == 0x2B992DDFA232)
		new_cookie = 0x2B992DDFA233;

	*(uintptr_t*)(stack_cookie) = new_cookie;
	return true;
}

/**
 * @brief 解析导入表
 * 
 * 解析驱动的导入表，将所有导入函数地址填充到IAT中
 * 如果模块不是ntoskrnl.exe，还会尝试从ntoskrnl.exe中解析未找到的函数
 * 
 * @param device_handle 设备句柄
 * @param imports 导入信息向量
 * @return true 解析成功
 * @return false 解析失败
 */
static bool ResolveImports(HANDLE device_handle, portable_executable::vec_imports imports) {
	for (const auto& current_import : imports) {
		ULONG64 Module = utils::GetKernelModuleAddress(current_import.module_name);
		if (!Module) {
#if !defined(DISABLE_OUTPUT)
			std::cout << "[-] 未找到依赖模块 " << current_import.module_name << std::endl;
#endif
			return false;
		}

		for (auto& current_function_data : current_import.function_datas) {
			ULONG64 function_address = intel_driver::GetKernelModuleExport(device_handle, Module, current_function_data.name);

			if (!function_address) {
				ULONG64 ntoskrnlAddr = utils::GetKernelModuleAddress("ntoskrnl.exe");
				if (Module != ntoskrnlAddr) {
					function_address = intel_driver::GetKernelModuleExport(device_handle, ntoskrnlAddr, current_function_data.name);
					if (!function_address) {
#if !defined(DISABLE_OUTPUT)
						std::cout << "[-] 解析导入函数失败 " << current_function_data.name << " (" << current_import.module_name << ")" << std::endl;
#endif
						return false;
					}
				}
			}

			*current_function_data.address = function_address;
		}
	}

	return true;
}

/**
 * @brief 映射驱动到内核
 * 
 * 执行完整的驱动映射流程：
 * 1. 验证PE格式和64位架构
 * 2. 在本地内存中准备驱动镜像
 * 3. 在内核中分配内存
 * 4. 复制节区数据
 * 5. 执行重定位
 * 6. 修复安全Cookie
 * 7. 解析导入表
 * 8. 写入内核内存
 * 9. 调用驱动入口点
 * 
 * @param device_handle 设备句柄
 * @param data 驱动文件数据
 * @return true 映射成功
 * @return false 映射失败
 */
bool kdmapper::MapDriver(HANDLE device_handle, BYTE* data) {
	if (!device_handle || device_handle == INVALID_HANDLE_VALUE) {
		kdmLog(L"[-] 无效的设备句柄" << std::endl);
		return false;
	}

	if (!data) {
		kdmLog(L"[-] 无效的驱动数据" << std::endl);
		return false;
	}

	const PIMAGE_NT_HEADERS64 nt_headers = portable_executable::GetNtHeaders(data);

	if (!nt_headers) {
		kdmLog(L"[-] PE镜像格式无效" << std::endl);
		return false;
	}

	if (nt_headers->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
		kdmLog(L"[-] 镜像不是64位" << std::endl);
		return false;
	}

	ULONG32 image_size = nt_headers->OptionalHeader.SizeOfImage;

	void* local_image_base = VirtualAlloc(nullptr, image_size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	if (!local_image_base) {
		kdmLog(L"[-] 分配本地内存失败" << std::endl);
		return false;
	}

	DWORD TotalVirtualHeaderSize = (IMAGE_FIRST_SECTION(nt_headers))->VirtualAddress;
	ULONG32 kernel_image_size = image_size - TotalVirtualHeaderSize;

	kdmLog(L"[+] 正在为驱动分配内核内存..." << std::endl);

	ULONG64 kernel_image_base = intel_driver::AllocatePool(device_handle, nt::POOL_TYPE::NonPagedPool, kernel_image_size);

	if (!kernel_image_base) {
		kdmLog(L"[-] 在内核中分配远程镜像失败" << std::endl);
		VirtualFree(local_image_base, 0, MEM_RELEASE);
		return false;
	}

	kdmLog(L"[+] 镜像基址已分配于 0x" << reinterpret_cast<void*>(kernel_image_base) << std::endl);

	memcpy(local_image_base, data, nt_headers->OptionalHeader.SizeOfHeaders);

	const PIMAGE_SECTION_HEADER current_image_section = IMAGE_FIRST_SECTION(nt_headers);

	for (auto i = 0; i < nt_headers->FileHeader.NumberOfSections; ++i) {
		if ((current_image_section[i].Characteristics & IMAGE_SCN_CNT_UNINITIALIZED_DATA) > 0)
			continue;
		auto local_section = reinterpret_cast<void*>(reinterpret_cast<ULONG64>(local_image_base) + current_image_section[i].VirtualAddress);
		memcpy(local_section, reinterpret_cast<void*>(reinterpret_cast<ULONG64>(data) + current_image_section[i].PointerToRawData), current_image_section[i].SizeOfRawData);
	}

	ULONG64 realBase = kernel_image_base;
	ULONG64 kernel_image_base_with_header = kernel_image_base - TotalVirtualHeaderSize;

	kdmLog(L"[+] 跳过 0x" << std::hex << TotalVirtualHeaderSize << L" 字节的PE头" << std::endl);

	RelocateImageByDelta(portable_executable::GetRelocs(local_image_base), kernel_image_base_with_header - nt_headers->OptionalHeader.ImageBase);

	if (!FixSecurityCookie(local_image_base, kernel_image_base_with_header)) {
		kdmLog(L"[-] 修复Cookie失败" << std::endl);
		VirtualFree(local_image_base, 0, MEM_RELEASE);
		intel_driver::FreePool(device_handle, kernel_image_base);
		return false;
	}

	if (!ResolveImports(device_handle, portable_executable::GetImports(local_image_base))) {
		kdmLog(L"[-] 解析导入表失败" << std::endl);
		VirtualFree(local_image_base, 0, MEM_RELEASE);
		intel_driver::FreePool(device_handle, kernel_image_base);
		return false;
	}

	if (!intel_driver::WriteMemory(device_handle, realBase, (PVOID)((uintptr_t)local_image_base + TotalVirtualHeaderSize), kernel_image_size)) {
		kdmLog(L"[-] 将本地镜像写入远程镜像失败" << std::endl);
		VirtualFree(local_image_base, 0, MEM_RELEASE);
		intel_driver::FreePool(device_handle, kernel_image_base);
		return false;
	}

	const ULONG64 address_of_entry_point = kernel_image_base_with_header + nt_headers->OptionalHeader.AddressOfEntryPoint;

	kdmLog(L"[<] 正在调用DriverEntry 0x" << reinterpret_cast<void*>(address_of_entry_point) << std::endl);

	NTSTATUS status = 0;
	if (!intel_driver::CallKernelFunction(device_handle, &status, address_of_entry_point)) {
		kdmLog(L"[-] 调用驱动入口点失败" << std::endl);
		VirtualFree(local_image_base, 0, MEM_RELEASE);
		intel_driver::FreePool(device_handle, kernel_image_base);
		return false;
	}

	kdmLog(L"[+] DriverEntry返回 0x" << std::hex << status << std::endl);

	VirtualFree(local_image_base, 0, MEM_RELEASE);

	return true;
}
