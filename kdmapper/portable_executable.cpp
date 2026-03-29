#include "portable_executable.hpp"
#include <Windows.h>

/**
 * @brief 获取PE文件的NT头
 * 
 * 解析PE文件并返回指向NT头的指针
 * 
 * @param image_base PE文件的基地址
 * @return PIMAGE_NT_HEADERS64 NT头指针，失败返回nullptr
 */
PIMAGE_NT_HEADERS64 portable_executable::GetNtHeaders(void* image_base)
{
	if (!image_base)
		return nullptr;

	const auto dos_header = static_cast<PIMAGE_DOS_HEADER>(image_base);

	if (dos_header->e_magic != IMAGE_DOS_SIGNATURE)
		return nullptr;

	const auto nt_headers = reinterpret_cast<PIMAGE_NT_HEADERS64>(reinterpret_cast<ULONG64>(image_base) + dos_header->e_lfanew);

	if (nt_headers->Signature != IMAGE_NT_SIGNATURE)
		return nullptr;

	return nt_headers;
}

/**
 * @brief 获取PE文件的重定位信息
 * 
 * 解析PE文件的重定位表并返回重定位信息列表
 * 
 * @param image_base PE文件的基地址
 * @return vec_relocs 重定位信息向量
 */
portable_executable::vec_relocs portable_executable::GetRelocs(void* image_base)
{
	vec_relocs result;

	if (!image_base)
		return result;

	const auto nt_headers = GetNtHeaders(image_base);

	if (!nt_headers)
		return result;

	const auto reloc_directory = nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];

	if (!reloc_directory.VirtualAddress || !reloc_directory.Size)
		return result;

	auto current_reloc_dir = reinterpret_cast<PIMAGE_BASE_RELOCATION>(reinterpret_cast<ULONG64>(image_base) + reloc_directory.VirtualAddress);

	const auto reloc_end = reinterpret_cast<PIMAGE_BASE_RELOCATION>(reinterpret_cast<ULONG64>(current_reloc_dir) + reloc_directory.Size);

	while (current_reloc_dir < reloc_end && current_reloc_dir->SizeOfBlock && current_reloc_dir->VirtualAddress)
	{
		RelocInfo reloc_info;

		reloc_info.address = reinterpret_cast<ULONG64>(image_base) + current_reloc_dir->VirtualAddress;
		reloc_info.item = reinterpret_cast<USHORT*>(reinterpret_cast<ULONG64>(current_reloc_dir) + sizeof(IMAGE_BASE_RELOCATION));
		reloc_info.count = (current_reloc_dir->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(USHORT);

		result.push_back(reloc_info);

		current_reloc_dir = reinterpret_cast<PIMAGE_BASE_RELOCATION>(reinterpret_cast<ULONG64>(current_reloc_dir) + current_reloc_dir->SizeOfBlock);
	}

	return result;
}

/**
 * @brief 获取PE文件的导入信息
 * 
 * 解析PE文件的导入表并返回导入信息列表
 * 
 * @param image_base PE文件的基地址
 * @return vec_imports 导入信息向量
 */
portable_executable::vec_imports portable_executable::GetImports(void* image_base)
{
	vec_imports result;

	if (!image_base)
		return result;

	const auto nt_headers = GetNtHeaders(image_base);

	if (!nt_headers)
		return result;

	const auto import_directory = nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

	if (!import_directory.VirtualAddress || !import_directory.Size)
		return result;

	auto current_import_desc = reinterpret_cast<PIMAGE_IMPORT_DESCRIPTOR>(reinterpret_cast<ULONG64>(image_base) + import_directory.VirtualAddress);

	while (current_import_desc->Name)
	{
		ImportInfo import_info;

		import_info.module_name = reinterpret_cast<char*>(reinterpret_cast<ULONG64>(image_base) + current_import_desc->Name);

		auto current_thunk = reinterpret_cast<PIMAGE_THUNK_DATA64>(reinterpret_cast<ULONG64>(image_base) + current_import_desc->FirstThunk);

		auto original_thunk = reinterpret_cast<PIMAGE_THUNK_DATA64>(reinterpret_cast<ULONG64>(image_base) + (current_import_desc->OriginalFirstThunk ? current_import_desc->OriginalFirstThunk : current_import_desc->FirstThunk));

		while (current_thunk->u1.AddressOfData)
		{
			ImportFunctionData function_data;

			function_data.address = reinterpret_cast<uint64_t*>(&current_thunk->u1.AddressOfData);

			if (IMAGE_SNAP_BY_ORDINAL64(original_thunk->u1.AddressOfData))
			{
				char ordinal_str[256];
				sprintf_s(ordinal_str, "#%llu", IMAGE_ORDINAL64(original_thunk->u1.AddressOfData));
				function_data.name = ordinal_str;
			}
			else
			{
				const auto import_by_name = reinterpret_cast<PIMAGE_IMPORT_BY_NAME>(reinterpret_cast<ULONG64>(image_base) + original_thunk->u1.AddressOfData);
				function_data.name = import_by_name->Name;
			}

			import_info.function_datas.push_back(function_data);

			++current_thunk;
			++original_thunk;
		}

		result.push_back(import_info);

		++current_import_desc;
	}

	return result;
}
