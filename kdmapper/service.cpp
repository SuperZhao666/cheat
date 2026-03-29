#include "service.hpp"
#include <Windows.h>
#include <string>
#include <iostream>

#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#endif

#ifndef STATUS_UNSUCCESSFUL
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001L)
#endif

#include "utils.hpp"

/**
 * @brief 注册并启动驱动服务
 * 
 * 创建Windows服务并启动指定的驱动程序
 * 
 * @param driver_path 驱动文件的完整路径
 * @param driver_name 驱动服务名称
 * @return NTSTATUS 操作状态
 */
NTSTATUS service::RegisterAndStart(const std::wstring& driver_path, const std::wstring& driver_name)
{
	const SC_HANDLE sc_manager = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CREATE_SERVICE);

	if (!sc_manager)
	{
		kdmLog(L"[-] Failed to open SCManager" << std::endl);
		return STATUS_UNSUCCESSFUL;
	}

	SC_HANDLE service_handle = OpenServiceW(sc_manager, driver_name.c_str(), SERVICE_ALL_ACCESS);

	if (service_handle)
	{
		kdmLog(L"[!] Service already exists, trying to start it..." << std::endl);

		if (!StartServiceW(service_handle, 0, nullptr))
		{
			const auto last_error = GetLastError();

			if (last_error == ERROR_SERVICE_ALREADY_RUNNING)
			{
				kdmLog(L"[+] Service already running" << std::endl);
				CloseServiceHandle(service_handle);
				CloseServiceHandle(sc_manager);
				return STATUS_SUCCESS;
			}
			else if (last_error == ERROR_PATH_NOT_FOUND)
			{
				kdmLog(L"[-] Service path not found, deleting and recreating" << std::endl);
				DeleteService(service_handle);
				CloseServiceHandle(service_handle);
				service_handle = nullptr;
			}
			else
			{
				kdmLog(L"[-] Failed to start service: " << last_error << std::endl);
				CloseServiceHandle(service_handle);
				CloseServiceHandle(sc_manager);
				return STATUS_UNSUCCESSFUL;
			}
		}
		else
		{
			kdmLog(L"[+] Service started successfully" << std::endl);
			CloseServiceHandle(service_handle);
			CloseServiceHandle(sc_manager);
			return STATUS_SUCCESS;
		}
	}

	if (!service_handle)
	{
		service_handle = CreateServiceW(
			sc_manager,
			driver_name.c_str(),
			driver_name.c_str(),
			SERVICE_ALL_ACCESS,
			SERVICE_KERNEL_DRIVER,
			SERVICE_DEMAND_START,
			SERVICE_ERROR_IGNORE,
			driver_path.c_str(),
			nullptr,
			nullptr,
			nullptr,
			nullptr,
			nullptr
		);

		if (!service_handle)
		{
			kdmLog(L"[-] Failed to create service: " << GetLastError() << std::endl);
			CloseServiceHandle(sc_manager);
			return STATUS_UNSUCCESSFUL;
		}
	}

	kdmLog(L"[+] Service created successfully" << std::endl);

	if (!StartServiceW(service_handle, 0, nullptr))
	{
		const auto last_error = GetLastError();

		if (last_error != ERROR_SERVICE_ALREADY_RUNNING)
		{
			kdmLog(L"[-] Failed to start service: " << last_error << std::endl);
			
			// Detailed error explanation
			std::cout << "[Service] Error code " << last_error << " means: ";
			switch (last_error) {
				case 193: std::cout << "ERROR_BAD_EXE_FORMAT - Driver file is corrupted or blocked by antivirus" << std::endl; break;
				case 577: std::cout << "ERROR_INVALID_IMAGE_HASH - Driver signature verification failed" << std::endl; break;
				case 1275: std::cout << "ERROR_DRIVER_BLOCKED - Driver is blocked by Windows" << std::endl; break;
				case 1058: std::cout << "ERROR_SERVICE_DISABLED - Service is disabled" << std::endl; break;
				case 1072: std::cout << "ERROR_SERVICE_MARKED_FOR_DELETE - Service marked for deletion" << std::endl; break;
				case 1075: std::cout << "ERROR_DEPENDENCY_NOT_EXISTS - Dependency service does not exist" << std::endl; break;
				default: std::cout << "Unknown error" << std::endl; break;
			}
			
			DeleteService(service_handle);
			CloseServiceHandle(service_handle);
			CloseServiceHandle(sc_manager);
			return STATUS_UNSUCCESSFUL;
		}
	}

	kdmLog(L"[+] Service started successfully" << std::endl);

	CloseServiceHandle(service_handle);
	CloseServiceHandle(sc_manager);

	return STATUS_SUCCESS;
}

/**
 * @brief 停止并删除驱动服务
 * 
 * 停止正在运行的驱动服务并从系统中删除
 * 
 * @param driver_name 驱动服务名称
 * @return NTSTATUS 操作状态
 */
NTSTATUS service::StopAndRemove(const std::wstring& driver_name)
{
	const SC_HANDLE sc_manager = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CREATE_SERVICE);

	if (!sc_manager)
	{
		kdmLog(L"[-] Failed to open SCManager" << std::endl);
		return STATUS_UNSUCCESSFUL;
	}

	const SC_HANDLE service_handle = OpenServiceW(sc_manager, driver_name.c_str(), SERVICE_ALL_ACCESS);

	if (!service_handle)
	{
		kdmLog(L"[-] Failed to open service" << std::endl);
		CloseServiceHandle(sc_manager);
		return STATUS_SUCCESS;
	}

	SERVICE_STATUS status;

	if (!ControlService(service_handle, SERVICE_CONTROL_STOP, &status))
	{
		const auto last_error = GetLastError();

		if (last_error != ERROR_SERVICE_NOT_ACTIVE)
		{
			kdmLog(L"[-] Failed to stop service: " << last_error << std::endl);
		}
		else
		{
			kdmLog(L"[+] Service already stopped" << std::endl);
		}
	}
	else
	{
		kdmLog(L"[+] Service stopped successfully" << std::endl);
	}

	if (!DeleteService(service_handle))
	{
		kdmLog(L"[-] Failed to delete service: " << GetLastError() << std::endl);
	}
	else
	{
		kdmLog(L"[+] Service deleted successfully" << std::endl);
	}

	CloseServiceHandle(service_handle);
	CloseServiceHandle(sc_manager);

	return STATUS_SUCCESS;
}
