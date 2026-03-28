#pragma once

#include <Windows.h>

/**
 * @brief KDMapper核心映射命名空间
 * 
 * 提供将驱动程序映射到内核内存的核心功能
 * 支持多种内存分配模式和回调机制
 */
namespace kdmapper
{
	/**
	 * @brief 内存分配模式枚举
	 * 
	 * 定义驱动映射时使用的内存分配方式
	 */
	enum class AllocationMode
	{
		AllocatePool,
		AllocateIndependentPages
	};

	/**
	 * @brief 映射回调函数类型
	 * 
	 * 在驱动映射完成后调用的回调函数
	 * 
	 * @param param1 第一个自定义参数指针
	 * @param param2 第二个自定义参数指针
	 * @param allocationPtr 分配的内存地址
	 * @param allocationSize 分配的内存大小
	 * @return true 继续执行驱动入口点
	 * @return false 取消驱动入口点调用
	 */
	typedef bool (*mapCallback)(ULONG64* param1, ULONG64* param2, ULONG64 allocationPtr, ULONG64 allocationSize);

	/**
	 * @brief 将驱动程序映射到内核内存
	 * 
	 * 执行完整的驱动映射流程：
	 * 1. 解析PE文件结构
	 * 2. 在内核中分配内存
	 * 3. 处理重定位和导入表
	 * 4. 修复安全Cookie
	 * 5. 调用驱动入口点
	 * 
	 * @param data 驱动程序的原始字节数据
	 * @param param1 传递给驱动入口点的第一个参数
	 * @param param2 传递给驱动入口点的第二个参数
	 * @param free 是否在驱动入口点返回后释放内存
	 * @param destroyHeader 是否销毁PE头
	 * @param mode 内存分配模式
	 * @param PassAllocationAddressAsFirstParam 是否将分配地址作为第一个参数传递
	 * @param callback 映射完成后的回调函数
	 * @param exitCode 输出参数，驱动入口点返回值
	 * @return ULONG64 分配的内核内存地址，失败返回0
	 */
	ULONG64 MapDriver(BYTE* data, ULONG64 param1 = 0, ULONG64 param2 = 0, bool free = false, bool destroyHeader = true, AllocationMode mode = AllocationMode::AllocatePool, bool PassAllocationAddressAsFirstParam = false, mapCallback callback = nullptr, NTSTATUS* exitCode = nullptr);
}
