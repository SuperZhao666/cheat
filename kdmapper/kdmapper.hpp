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
	 * @param device_handle 设备句柄
	 * @param data 驱动程序的原始字节数据
	 * @return true 映射成功
	 * @return false 映射失败
	 */
	bool MapDriver(HANDLE device_handle, BYTE* data);
}
