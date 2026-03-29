#pragma once
#include <Windows.h>
#include <vector>
#include <string>

/**
 * @brief 可移植可执行文件解析命名空间
 * 
 * 提供PE文件格式的解析功能，包括：
 * - NT头解析
 * - 节区解析
 * - 重定位表解析
 * - 导入表解析
 */
namespace portable_executable
{
	/**
	 * @brief 重定位块结构体
	 * 
	 * 存储单个重定位块的信息
	 */
	typedef struct _RelocInfo
	{
		ULONG count;
		USHORT* item;
		ULONG64 address;
	} RelocInfo, * PRelocInfo;

	/**
	 * @brief 重定位信息向量类型
	 */
	using vec_relocs = std::vector<RelocInfo>;

	/**
	 * @brief 导入函数数据结构体
	 * 
	 * 存储单个导入函数的信息
	 */
	typedef struct _ImportFunctionData
	{
		uint64_t* address;
		std::string name;
	} ImportFunctionData;

	/**
	 * @brief 导入信息结构体
	 * 
	 * 存储单个模块的导入信息
	 */
	typedef struct _ImportInfo
	{
		std::string module_name;
		std::vector<ImportFunctionData> function_datas;
	} ImportInfo, * PImportInfo;

	/**
	 * @brief 导入信息向量类型
	 */
	using vec_imports = std::vector<ImportInfo>;

	/**
	 * @brief 获取PE文件的NT头
	 * 
	 * 解析PE文件并返回指向NT头的指针
	 * 
	 * @param image_base PE文件的基地址
	 * @return PIMAGE_NT_HEADERS64 NT头指针，失败返回nullptr
	 */
	PIMAGE_NT_HEADERS64 GetNtHeaders(void* image_base);

	/**
	 * @brief 获取PE文件的重定位信息
	 * 
	 * 解析PE文件的重定位表并返回重定位信息列表
	 * 
	 * @param image_base PE文件的基地址
	 * @return vec_relocs 重定位信息向量
	 */
	vec_relocs GetRelocs(void* image_base);

	/**
	 * @brief 获取PE文件的导入信息
	 * 
	 * 解析PE文件的导入表并返回导入信息列表
	 * 
	 * @param image_base PE文件的基地址
	 * @return vec_imports 导入信息向量
	 */
	vec_imports GetImports(void* image_base);
}
