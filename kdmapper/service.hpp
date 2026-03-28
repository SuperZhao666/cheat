#pragma once
#include <Windows.h>

/**
 * @brief Windows服务管理命名空间
 * 
 * 提供驱动服务的注册、启动、停止和删除功能
 * 用于管理Windows内核驱动程序的生命周期
 */
namespace service
{
	/**
	 * @brief 注册并启动驱动服务
	 * 
	 * 创建Windows服务并启动指定的驱动程序
	 * 
	 * @param driver_path 驱动文件的完整路径
	 * @param driver_name 驱动服务名称
	 * @return NTSTATUS 操作状态
	 */
	NTSTATUS RegisterAndStart(const std::wstring& driver_path, const std::wstring& driver_name);

	/**
	 * @brief 停止并删除驱动服务
	 * 
	 * 停止正在运行的驱动服务并从系统中删除
	 * 
	 * @param driver_name 驱动服务名称
	 * @return NTSTATUS 操作状态
	 */
	NTSTATUS StopAndRemove(const std::wstring& driver_name);
}
