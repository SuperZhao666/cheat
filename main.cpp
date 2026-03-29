#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <string>
#include <TlHelp32.h> 
#include <winioctl.h>
#include <initguid.h>
#include <ntddstor.h>
#include "utils.hpp"
#include "skStr.h"
#include "protects.h"

#pragma comment(linker, "/DELAYLOAD:VMProtectSDK64.dll")
#pragma comment(lib, "delayimp.lib")

#include "VMProtect/VMProtectsdk.h"
#include <thread>
#include "Driver/driver.hpp"
#include "Game/globals.hpp"
#include "Overlay/render.hpp"
#include "Game/cheat.hpp"
#include "Overlay/menu.hpp"
#include "Game/driver.hpp"
#include "protect2/xorstr.hpp"
#include "colorcmd.h"
#include "kdmapper/kdmapper.hpp"
#include "kdmapper/intel_driver.hpp"
#include "Protection/Protection.hpp"
#include "Protection/TraceCleaner.hpp"

#pragma comment(lib, "VMProtect/VMProtectSDK64.lib") 
#pragma comment(lib, "x64/ntdll.lib")

static bool g_vmpAvailable = false;

static void TryInitVMProtect()
{
    __try
    {
        VMProtectBeginUltra("main");
        g_vmpAvailable = true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        std::cout << skCrypt("[WARN] VMProtect SDK not available, running without protection.") << std::endl;
        g_vmpAvailable = false;
    }
}

static bool TryVMProtectChecks()
{
    if (!g_vmpAvailable) return true;
    
    __try
    {
        if (VMProtectIsDebuggerPresent(true))
        {
            std::cout << skCrypt("[Security] Debugger detected!") << std::endl;
            return false;
        }
        
        if (VMProtectIsVirtualMachinePresent())
        {
            std::cout << skCrypt("[Security] Virtual machine detected!") << std::endl;
            return false;
        }
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
        std::cout << skCrypt("[WARN] VMProtect check failed, continuing...") << std::endl;
    }
    return true;
}

static void TryVMProtectEnd()
{
    if (g_vmpAvailable)
    {
        __try { VMProtectEnd(); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
}

std::string tm_to_readable_time(tm ctx);
static std::time_t string_to_timet(std::string timestamp);
static std::tm timet_to_tm(time_t timestamp);
const std::string compilation_date = (std::string)skCrypt(__DATE__);
const std::string compilation_time = (std::string)skCrypt(__TIME__);


int runPE64(
    LPPROCESS_INFORMATION lpPI,
    LPSTARTUPINFOW lpSI,
    LPVOID lpImage,
    LPWSTR wszArgs,
    SIZE_T szArgs
)
{
    WCHAR wszFilePath[MAX_PATH];
    if (!GetModuleFileNameW(
        NULL,
        wszFilePath,
        MAX_PATH
    ))
    {
        return -1;
    }
    WCHAR wszArgsBuffer[MAX_PATH + 2048];
    ZeroMemory(wszArgsBuffer, sizeof(wszArgsBuffer));
    size_t length = wcslen(wszFilePath);
    
    if (length >= MAX_PATH) {
        return -1;
    }
    
    wmemcpy(wszArgsBuffer, wszFilePath, length);
    wszArgsBuffer[length] = L' ';
    
    size_t remainingSpace = MAX_PATH + 2048 - length - 1;
    if (szArgs > remainingSpace * sizeof(WCHAR)) {
        return -1;
    }
    
    wmemcpy(wszArgsBuffer + length + 1, wszArgs, szArgs / sizeof(WCHAR));
    
    PIMAGE_DOS_HEADER lpDOSHeader =
        reinterpret_cast<PIMAGE_DOS_HEADER>(lpImage);
    PIMAGE_NT_HEADERS lpNTHeader =
        reinterpret_cast<PIMAGE_NT_HEADERS>(
            static_cast<DWORD64>(reinterpret_cast<uintptr_t>(lpImage)) + lpDOSHeader->e_lfanew
            );
    if (lpNTHeader->Signature != IMAGE_NT_SIGNATURE)
    {
        return -2;
    }
    if (!CreateProcessW(
        NULL,
        wszArgsBuffer,
        NULL,
        NULL,
        TRUE,
        CREATE_SUSPENDED,
        NULL,
        NULL,
        lpSI,
        lpPI
    ))
    {
        return -3;
    }
    CONTEXT stCtx;
    ZeroMemory(&stCtx, sizeof stCtx);
    stCtx.ContextFlags = CONTEXT_FULL;
    if (!GetThreadContext(lpPI->hThread, &stCtx))
    {
        TerminateProcess(
            lpPI->hProcess,
            -4
        );
        return -4;
    }
    LPVOID lpImageBase = VirtualAllocEx(
        lpPI->hProcess,
        reinterpret_cast<LPVOID>(lpNTHeader->OptionalHeader.ImageBase),
        lpNTHeader->OptionalHeader.SizeOfImage,
        MEM_COMMIT | MEM_RESERVE,
        PAGE_EXECUTE_READWRITE
    );
    if (lpImageBase == NULL)
    {
        TerminateProcess(
            lpPI->hProcess,
            -5
        );
        return -5;
    }
    if (!WriteProcessMemory(
        lpPI->hProcess,
        lpImageBase,
        lpImage,
        lpNTHeader->OptionalHeader.SizeOfHeaders,
        NULL
    ))
    {
        TerminateProcess(
            lpPI->hProcess,
            -6
        );
        return -6;
    }

    for (
        SIZE_T iSection = 0;
        iSection < lpNTHeader->FileHeader.NumberOfSections;
        ++iSection
        )
    {
        PIMAGE_SECTION_HEADER stSectionHeader =
            reinterpret_cast<PIMAGE_SECTION_HEADER>(
                reinterpret_cast<DWORD64>(lpImage) +
                lpDOSHeader->e_lfanew +
                sizeof(IMAGE_NT_HEADERS64) +
                sizeof(IMAGE_SECTION_HEADER) * iSection
                );
        if (!WriteProcessMemory(
            lpPI->hProcess,
            reinterpret_cast<LPVOID>(
                reinterpret_cast<DWORD64>(lpImageBase) +
                stSectionHeader->VirtualAddress
                ),
            reinterpret_cast<LPVOID>(
                reinterpret_cast<DWORD64>(lpImage) +
                stSectionHeader->PointerToRawData
                ),
            stSectionHeader->SizeOfRawData,
            NULL
        ))
        {
            TerminateProcess(
                lpPI->hProcess,
                -7
            );
            return -7;
        }
    }
    if (!WriteProcessMemory(
        lpPI->hProcess,
        reinterpret_cast<LPVOID>(
            stCtx.Rdx + sizeof(LPVOID) * 2
            ),
        &lpImageBase,
        sizeof(LPVOID),
        NULL
    ))
    {
        TerminateProcess(
            lpPI->hProcess,
            -8
        );
        return -8;
    }
    stCtx.Rcx = reinterpret_cast<DWORD64>(lpImageBase) +
        lpNTHeader->OptionalHeader.AddressOfEntryPoint;
    if (!SetThreadContext(
        lpPI->hThread,
        &stCtx
    ))
    {
        TerminateProcess(
            lpPI->hProcess,
            -9
        );
        return -9;
    }
    if (!ResumeThread(lpPI->hThread))
    {
        TerminateProcess(
            lpPI->hProcess,
            -10
        );
        return -10;
    }
    return 0;
}

int GetProcessID(const char* procname) {

    HANDLE hSnapshot;
    PROCESSENTRY32 pe;
    int pid = 0;
    BOOL hResult;

    hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (INVALID_HANDLE_VALUE == hSnapshot) return 0;

    pe.dwSize = sizeof(PROCESSENTRY32);

    hResult = Process32First(hSnapshot, &pe);

    while (hResult) {
        if (strcmp(procname, pe.szExeFile) == 0) {
            pid = pe.th32ProcessID;
            break;
        }
        hResult = Process32Next(hSnapshot, &pe);
    }

    CloseHandle(hSnapshot);
    return pid;
}
auto render() -> void
{
    ImGui_ImplWin32_NewFrame();
    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();
    drawmenu();
    Cheat::CheatLoop();
    ImGui::EndFrame();
    p_Device->SetRenderState(D3DRS_ZENABLE, false);
    p_Device->SetRenderState(D3DRS_ALPHABLENDENABLE, false);
    p_Device->SetRenderState(D3DRS_SCISSORTESTENABLE, false);
    p_Device->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);

    if (p_Device->BeginScene() >= 0)
    {
        ImGui::Render();
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        p_Device->EndScene();
    }

    HRESULT result = p_Device->Present(NULL, NULL, NULL, NULL);

    if (result == D3DERR_DEVICELOST && p_Device->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
    {
        ImGui_ImplDX9_InvalidateDeviceObjects();
        p_Device->Reset(&d3dpp);
        ImGui_ImplDX9_CreateDeviceObjects();
    }
}

void startOverlayProcess() {
    SetupWindow();
    DirectXInit(MyWnd);
    static RECT old_rc;
    ZeroMemory(&Message, sizeof(MSG));

    while (Message.message != WM_QUIT) {
        if (PeekMessage(&Message, MyWnd, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }
        HWND hwnd_active = GetForegroundWindow();

        if (hwnd_active == GameWnd) {
            HWND hwndtest = GetWindow(hwnd_active, GW_HWNDPREV);
            SetWindowPos(MyWnd, hwndtest, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        }
        RECT rc;
        POINT xy;
        ZeroMemory(&rc, sizeof(RECT));
        ZeroMemory(&xy, sizeof(POINT));
        GetClientRect(GameWnd, &rc);
        ClientToScreen(GameWnd, &xy);
        rc.left = xy.x;
        rc.top = xy.y;
        ImGuiIO& io = ImGui::GetIO();
        io.ImeWindowHandle = GameWnd;
        POINT p;
        GetCursorPos(&p);
        io.MousePos.x = p.x - xy.x;
        io.MousePos.y = p.y - xy.y;

        static bool leftButtonPressed = false;
        static bool rightButtonPressed = false;
        
        if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) {
            if (!leftButtonPressed) {
                io.MouseDown[0] = true;
                io.MouseClicked[0] = true;
                io.MouseClickedPos[0].x = io.MousePos.x;
                io.MouseClickedPos[0].y = io.MousePos.y;
                leftButtonPressed = true;
            } else {
                io.MouseClicked[0] = false;
            }
        }
        else {
            io.MouseDown[0] = false;
            io.MouseClicked[0] = false;
            leftButtonPressed = false;
        }

        if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) {
            if (!rightButtonPressed) {
                io.MouseDown[1] = true;
                io.MouseClicked[1] = true;
                io.MouseClickedPos[1].x = io.MousePos.x;
                io.MouseClickedPos[1].y = io.MousePos.y;
                rightButtonPressed = true;
            } else {
                io.MouseClicked[1] = false;
            }
        }
        else {
            io.MouseDown[1] = false;
            io.MouseClicked[1] = false;
            rightButtonPressed = false;
        }
        render();
        Sleep(4);
    }
    ImGui_ImplDX9_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanuoD3D();
    DestroyWindow(MyWnd);
}


void StartLooop() {

    system("cls");
    std::cout << "========================================" << std::endl;
    std::cout << "    Kernel Driver Loader - Starting     " << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "[INFO] This program requires Administrator privileges!" << std::endl;
    std::cout << "[INFO] Test Signing Mode status will be checked..." << std::endl;
    std::cout << std::endl;

    // RESTORED: Production mode - enable driver loading
    bool testMode = false;  // Disable test mode in production
    
    if (testMode) {
        std::cout << "[TEST MODE] Test mode enabled - skipping driver loading" << std::endl;
        
        // Set fake values for testing
        Globals::processid = GetProcessID(skCrypt("VALORANT-Win64-Shipping.exe"));
        if (Globals::processid == 0) {
            std::cout << "[TEST MODE] VALORANT not running, using fake PID" << std::endl;
            Globals::processid = 1234;  // Fake PID for testing
        }
        
        std::cout << "[TEST MODE] Starting overlay without driver..." << std::endl;
        std::cout << "[TEST MODE] Menu Key: INSERT" << std::endl;
        std::cout << "[TEST MODE] Press any key to start overlay..." << std::endl;
        system("pause");
        
        // Initialize overlay with desktop as target
        Globals::Entryhwnd = GetDesktopWindow();
        
        std::thread overlayThread(startOverlayProcess);
        if (!overlayThread.joinable()) {
            std::cout << "[TEST MODE] ERROR: Failed to create overlay thread" << std::endl;
            system("pause");
            return;
        }
        overlayThread.detach();
        
        std::cout << "[TEST MODE] Overlay started. Press INSERT to toggle menu." << std::endl;
        std::cout << "[TEST MODE] Press any key to exit..." << std::endl;
        system("pause");
        return;
    }

    // ============================================
    // STEP 1: Load vulnerable Intel driver
    // ============================================
    std::cout << "[STEP 1] Loading vulnerable Intel driver (iqvw64e.sys)..." << std::endl;
    std::cout << "[STEP 1] This driver has a valid signature and can be loaded normally." << std::endl;
    std::cout.flush();
    
    HANDLE iqvw64e_device_handle = intel_driver::Load();
    if (iqvw64e_device_handle == INVALID_HANDLE_VALUE || iqvw64e_device_handle == NULL) {
        std::cout << std::endl;
        std::cout << "[ERROR] Failed to load vulnerable driver!" << std::endl;
        std::cout << std::endl;
        std::cout << "[ERROR] Possible causes:" << std::endl;
        std::cout << "  1. Vulnerable Driver Blocklist is enabled" << std::endl;
        std::cout << "     -> Run: reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\CI\\Config\" /v \"VulnerableDriverBlocklistEnable\" /t REG_DWORD /d 0 /f" << std::endl;
        std::cout << "  2. Driver already loaded from previous run" << std::endl;
        std::cout << "     -> Restart your computer" << std::endl;
        std::cout << "  3. Anti-virus is blocking the driver" << std::endl;
        std::cout << "     -> Temporarily disable your anti-virus" << std::endl;
        std::cout << "  4. Secure Boot is enabled" << std::endl;
        std::cout << "     -> Disable Secure Boot in BIOS" << std::endl;
        std::cout << std::endl;
        system("pause");
        exit(0);
    }
    std::cout << "[STEP 1] SUCCESS: Vulnerable driver loaded!" << std::endl;
    std::cout << std::endl;

    // ============================================
    // STEP 2: Map custom driver into kernel
    // ============================================
    std::cout << "[STEP 2] Mapping custom driver into kernel memory..." << std::endl;
    std::cout << "[STEP 2] Driver data size: " << sizeof(DriverData::rawData) << " bytes" << std::endl;
    std::cout << "[STEP 2] Using kdmapper technique to bypass signature verification..." << std::endl;
    std::cout.flush();
    
    bool mapResult = false;
    try {
        mapResult = kdmapper::MapDriver(iqvw64e_device_handle, const_cast<PBYTE>(DriverData::rawData));
        std::cout << "[STEP 2] MapDriver result: " << (mapResult ? "SUCCESS" : "FAILED") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[EXCEPTION] MapDriver failed: " << e.what() << std::endl;
        mapResult = false;
    } catch (...) {
        std::cout << "[EXCEPTION] MapDriver failed with unknown exception" << std::endl;
        mapResult = false;
    }
    std::cout << std::endl;
    
    // ============================================
    // STEP 3: Clear traces
    // ============================================
    std::cout << "[STEP 3] Clearing driver loading traces..." << std::endl;
    std::cout.flush();
    
    try {
        std::cout << "[STEP 3.1] Clearing MmUnloadedDrivers list..." << std::endl;
        std::cout.flush();
        bool result1 = intel_driver::ClearMmUnloadedDrivers(iqvw64e_device_handle);
        std::cout << "[STEP 3.1] MmUnloadedDrivers: " << (result1 ? "SUCCESS" : "SKIPPED (already clean)") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[STEP 3.1] Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cout << "[STEP 3.1] Unknown exception" << std::endl;
    }
    
    try {
        std::cout << "[STEP 3.2] Clearing KernelHashBucketList..." << std::endl;
        std::cout.flush();
        bool result2 = intel_driver::ClearKernelHashBucketList(iqvw64e_device_handle);
        std::cout << "[STEP 3.2] KernelHashBucketList: " << (result2 ? "SUCCESS" : "SKIPPED") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[STEP 3.2] Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cout << "[STEP 3.2] Unknown exception" << std::endl;
    }
    
    try {
        std::cout << "[STEP 3.3] Clearing PiDDBCacheTable..." << std::endl;
        std::cout.flush();
        bool result3 = intel_driver::ClearPiDDBCacheTable(iqvw64e_device_handle);
        std::cout << "[STEP 3.3] PiDDBCacheTable: " << (result3 ? "SUCCESS" : "SKIPPED") << std::endl;
    } catch (const std::exception& e) {
        std::cout << "[STEP 3.3] Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cout << "[STEP 3.3] Unknown exception" << std::endl;
    }
    
    std::cout << "[STEP 3] Trace clearing completed" << std::endl;
    std::cout << std::endl;
    system("pause");

    // ============================================
    // STEP 3.5: Clear ETW and Event Logs
    // ============================================
    std::cout << "[STEP 3.5] Clearing ETW and system traces..." << std::endl;
    TraceCleaner::ClearAllTraces();
    std::cout << "[STEP 3.5] ETW and system traces cleared" << std::endl;
    std::cout << std::endl;
    system("pause");
    
    // ============================================
    // STEP 4: Unload vulnerable driver
    // ============================================
    std::cout << "[STEP 4] Unloading vulnerable driver..." << std::endl;
    intel_driver::Unload(iqvw64e_device_handle);
    std::cout << "[STEP 4] Vulnerable driver unloaded" << std::endl;
    std::cout << std::endl;

    if (!mapResult) {
        std::cout << "[ERROR] Failed to map custom driver!" << std::endl;
        std::cout << std::endl;
        std::cout << "[ERROR] Possible causes:" << std::endl;
        std::cout << "  1. HVCI (Hypervisor-Protected Code Integrity) is enabled" << std::endl;
        std::cout << "     -> Disable in Windows Security > Device Security > Kernel Isolation" << std::endl;
        std::cout << "  2. Driver data is corrupted or incompatible" << std::endl;
        std::cout << "  3. Windows version is not compatible" << std::endl;
        std::cout << std::endl;
        system("pause");
        exit(0);
    }

    std::cout << "[SUCCESS] Custom driver mapped successfully!" << std::endl;
    system("pause");
    system("cls");
    
    // ============================================
    // STEP 5: Establish driver communication
    // ============================================
    std::cout << "[STEP 5] Establishing driver communication..." << std::endl;
    std::cout << "[STEP 5] Searching for driver interface..." << std::endl;
    std::cout.flush();
    
    if (mem::find_driver()) {
        std::cout << "[STEP 5] SUCCESS: Driver communication established!" << std::endl;
        system("pause");
        system("cls");
    }
    else {
        std::cout << "[ERROR] Driver communication failed!" << std::endl;
        std::cout << "[ERROR] The driver was mapped but cannot be contacted." << std::endl;
        std::cout << "[ERROR] This may indicate a driver initialization problem." << std::endl;
        std::cout << std::endl;
        system("pause");
        exit(0);
    }

    // ============================================
    // STEP 6: Wait for game process
    // ============================================
    std::cout << "[STEP 6] Waiting for game process..." << std::endl;
    std::cout << "[STEP 6] Target process: VALORANT-Win64-Shipping.exe" << std::endl;
    std::cout << "[STEP 6] Please start the game if not already running..." << std::endl;
    std::cout.flush();
    
    int waitCount = 0;
    while (Globals::Entryhwnd == NULL)
    {
        if (waitCount % 50 == 0) {
            std::cout << "\r[STEP 6] Waiting for game window... (" << (waitCount/50) << "s)" << std::flush;
        }
        Sleep(20);
        waitCount++;
        
        Globals::processid = GetProcessID(skCrypt("VALORANT-Win64-Shipping.exe"));
        if (Globals::processid != 0) {
            std::cout << std::endl;
            std::cout << "[STEP 6] Game process found! PID: " << Globals::processid << std::endl;
        }
        
        Globals::Entryhwnd = get_process_wnd(Globals::processid);
        if (Globals::Entryhwnd != NULL) {
            std::cout << "[STEP 6] Game window found! HWND: " << Globals::Entryhwnd << std::endl;
        }
    }
    
    std::cout << std::endl;
    std::cout << "[STEP 6] SUCCESS: Game detected!" << std::endl;
    system("pause");
    system("cls");
    
    // ============================================
    // STEP 7: Initialize game memory access
    // ============================================
    std::cout << "[STEP 7] Initializing game memory access..." << std::endl;
    
    if (mem::find_process(skCrypt("VALORANT-Win64-Shipping.exe")))
    {
        std::cout << "[STEP 7] Process found in memory driver" << std::endl;
        
        GetVirtualAddy() = retrieve_guarded();
        std::cout << "[STEP 7] Guarded region retrieved" << std::endl;
        
        mem::find_image();
        std::cout << "[STEP 7] Game image base found" << std::endl;
    }
    else {
        std::cout << "[ERROR] Failed to find game process in driver!" << std::endl;
        system("pause");
        exit(0);
    }
    std::cout << std::endl;

    // ============================================
    // STEP 8: Start overlay and cheat loop
    // ============================================
    std::cout << "========================================" << std::endl;
    std::cout << "    Initialization Complete!            " << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "[INFO] Menu Toggle Key: INSERT" << std::endl;
    std::cout << "[INFO] Starting overlay window..." << std::endl;
    std::cout << std::endl;
    
    HANDLE hdl = CreateThread(nullptr, NULL, reinterpret_cast<LPTHREAD_START_ROUTINE>(startOverlayProcess), nullptr, NULL, nullptr);
    if (hdl) {
        std::cout << "[STEP 8] Overlay thread created successfully" << std::endl;
        CloseHandle(hdl);
    } else {
        std::cout << "[ERROR] Failed to create overlay thread!" << std::endl;
    }

    std::cout << "[STEP 8] Starting game cache thread..." << std::endl;
    std::thread(Cheat::CacheGame).detach();
    
    std::cout << std::endl;
    std::cout << "[SUCCESS] All systems initialized!" << std::endl;
    std::cout << "[INFO] Press INSERT to toggle the menu" << std::endl;
    std::cout << std::endl;
}
std::string getFirstHddSerialNumber() {
    //get a handle to the first physical drive
    HANDLE h = CreateFileW(L"\\\\.\\PhysicalDrive0", 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return {};
    //an std::unique_ptr is used to perform cleanup automatically when returning (i.e. to avoid code duplication)
    std::unique_ptr<std::remove_pointer<HANDLE>::type, void(*)(HANDLE)> hDevice{ h, [](HANDLE handle) {CloseHandle(handle); } };
    //initialize a STORAGE_PROPERTY_QUERY data structure (to be used as input to DeviceIoControl)
    STORAGE_PROPERTY_QUERY storagePropertyQuery{};
    storagePropertyQuery.PropertyId = StorageDeviceProperty;
    storagePropertyQuery.QueryType = PropertyStandardQuery;
    //initialize a STORAGE_DESCRIPTOR_HEADER data structure (to be used as output from DeviceIoControl)
    STORAGE_DESCRIPTOR_HEADER storageDescriptorHeader{};
    //the next call to DeviceIoControl retrieves necessary size (in order to allocate a suitable buffer)
    //call DeviceIoControl and return an empty std::string on failure
    DWORD dwBytesReturned = 0;
    if (!DeviceIoControl(hDevice.get(), IOCTL_STORAGE_QUERY_PROPERTY, &storagePropertyQuery, sizeof(STORAGE_PROPERTY_QUERY),
        &storageDescriptorHeader, sizeof(STORAGE_DESCRIPTOR_HEADER), &dwBytesReturned, NULL))
        return {};
    //allocate a suitable buffer
    const DWORD dwOutBufferSize = storageDescriptorHeader.Size;
    std::unique_ptr<BYTE[]> pOutBuffer{ new BYTE[dwOutBufferSize]{} };
    //call DeviceIoControl with the allocated buffer
    if (!DeviceIoControl(hDevice.get(), IOCTL_STORAGE_QUERY_PROPERTY, &storagePropertyQuery, sizeof(STORAGE_PROPERTY_QUERY),
        pOutBuffer.get(), dwOutBufferSize, &dwBytesReturned, NULL))
        return {};
    //read and return the serial number out of the output buffer
    STORAGE_DEVICE_DESCRIPTOR* pDeviceDescriptor = reinterpret_cast<STORAGE_DEVICE_DESCRIPTOR*>(pOutBuffer.get());
    const DWORD dwSerialNumberOffset = pDeviceDescriptor->SerialNumberOffset;
    if (dwSerialNumberOffset == 0) return {};
    const char* serialNumber = reinterpret_cast<const char*>(pOutBuffer.get() + dwSerialNumberOffset);
    return serialNumber;
}

int main()
{
    TryInitVMProtect();
    
    if (!TryVMProtectChecks())
    {
        std::cout << "VMProtect checks failed, continuing anyway..." << std::endl;
        system("pause");
    }
    
    try
    {
        std::cout << "========================================" << std::endl;
        std::cout << "Program started!" << std::endl;
        std::cout << "Press Enter to continue..." << std::endl;
        std::cout << "========================================" << std::endl;
        std::cin.get();
        
        std::cout << "[DEBUG] Step 1: Initializing anti-debug threads..." << std::endl;
        std::cout.flush();
        system("pause");
        
        std::thread anti(SpyPrograms);
        anti.detach();
        std::cout << "[DEBUG] SpyPrograms thread started" << std::endl;
        
        std::thread anti2(findwind);
        anti2.detach();
        std::cout << "[DEBUG] findwind thread started" << std::endl;
        
        // TEMPORARILY DISABLED: VM detection thread for testing
        // std::thread anti3(vmdedect);
        // anti3.detach();
        std::cout << "[DEBUG] vmdedect thread DISABLED for testing" << std::endl;
        system("pause");
        
        std::cout << "[DEBUG] Step 2: Running driver detection..." << std::endl;
        system("pause");
        driverdetect();
        std::cout << "[DEBUG] driverdetect passed" << std::endl;
        system("pause");
        
        std::cout << "[DEBUG] Step 3: Running DebugControl..." << std::endl;
        system("pause");
        DebugControl();
        std::cout << "[DEBUG] DebugControl passed" << std::endl;
        system("pause");
        
        std::cout << "[DEBUG] Step 4: Running DebugControl2..." << std::endl;
        system("pause");
        DebugControl2();
        std::cout << "[DEBUG] DebugControl2 passed" << std::endl;
        system("pause");

        std::cout << "[DEBUG] Step 5: Initializing protection module..." << std::endl;
        system("pause");
        if (!Protection::Initialize(nullptr))
        {
            std::cout << skCrypt("[ERROR] Protection initialization failed: ") 
                      << Protection::GetThreatInfo() << std::endl;
            system("pause");
            return -1;
        }
        std::cout << "[DEBUG] Protection initialized successfully" << std::endl;
        system("pause");

        Sleep(200);
        
        setlocale(LC_ALL, "English");
        
        std::cout << "[DEBUG] Step 6: Starting main loop..." << std::endl;
        std::cout.flush();
        system("pause");
        
        StartLooop();
        
        std::cout << skCrypt("Program ended. Press any key to exit...") << std::endl;
        system("pause");
    }
    catch (const std::exception& e)
    {
        std::cerr << "[EXCEPTION] " << e.what() << std::endl;
        system("pause");
        TryVMProtectEnd();
        return -1;
    }
    catch (...)
    {
        std::cerr << "[EXCEPTION] Unknown exception occurred" << std::endl;
        system("pause");
        TryVMProtectEnd();
        return -1;
    }
    
    TryVMProtectEnd();
    return 0;
}

std::string tm_to_readable_time(tm ctx) {
    char buffer[80];

    strftime(buffer, sizeof(buffer), "%a %m/%d/%y %H:%M:%S %Z", &ctx);

    return std::string(buffer);
}

static std::time_t string_to_timet(std::string timestamp) {
    auto cv = strtol(timestamp.c_str(), NULL, 10); // long

    return (time_t)cv;
}

static std::tm timet_to_tm(time_t timestamp) {
    std::tm context;

    localtime_s(&context, &timestamp);

    return context;
}
