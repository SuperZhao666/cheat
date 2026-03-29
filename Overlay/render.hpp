#pragma once
#include <Windows.h>
#include <d3d9.h>
#include <dwmapi.h>
#include <atlbase.h>
#include <atlconv.h>
#include <tchar.h>
#include <vector>
#include "../Includes/Imgui/imgui_internal.h"
#include "../Includes/Imgui/imgui.h"
#include "../Includes/Imgui/imgui_impl_win32.h"
#include "../Includes/Imgui/imgui_impl_dx9.h"
#include "../Game/globals.hpp"
#include "../Game/structs.hpp"
#include "../Driver/driver.hpp"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "Dwmapi.lib")

// Direct3D texture
inline LPDIRECT3DTEXTURE9 d3d9_texture = nullptr;

// Direct3D objects and device
inline IDirect3D9Ex* p_Object = NULL;      // Direct3D object
inline IDirect3DDevice9Ex* p_Device = NULL; // Direct3D device
inline D3DPRESENT_PARAMETERS p_Params = { NULL }; // Present parameters

// Window handles
inline HWND MyWnd = NULL;    // Overlay window
inline HWND GameWnd = NULL;  // Game window
inline MSG Message = { NULL }; // Message structure

inline RECT GameRect = { NULL }; // Game window rect
inline D3DPRESENT_PARAMETERS d3dpp; // D3D present parameters

// Screen dimensions - initialized lazily
inline ULONG Width = 0;
inline ULONG Height = 0;
inline DWORD ScreenCenterX = 0;
inline DWORD ScreenCenterY = 0;
inline ULONG linescreen = 0;

// Initialize screen dimensions
inline void InitScreenDimensions()
{
    Width = GetSystemMetrics(SM_CXSCREEN);
    Height = GetSystemMetrics(SM_CYSCREEN);
    ScreenCenterX = Width / 2;
    ScreenCenterY = Height / 2;
}

void render();

/**
 * Initialize Direct3D
 * Create Direct3D device and initialize ImGui
 */
inline HRESULT DirectXInit(HWND hWnd)
{
    // Initialize screen dimensions first
    InitScreenDimensions();
    
	if (FAILED(Direct3DCreate9Ex(D3D_SDK_VERSION, &p_Object)))
		exit(3);

	D3DPRESENT_PARAMETERS p_Params = { 0 };
	p_Params.Windowed = TRUE;
	p_Params.SwapEffect = D3DSWAPEFFECT_DISCARD;
	p_Params.hDeviceWindow = hWnd;
	p_Params.MultiSampleQuality = D3DMULTISAMPLE_NONE;
	p_Params.BackBufferFormat = D3DFMT_A8R8G8B8;
	p_Params.BackBufferWidth = Width;
	p_Params.BackBufferHeight = Height;
	p_Params.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
	p_Params.EnableAutoDepthStencil = TRUE;
	p_Params.AutoDepthStencilFormat = D3DFMT_D16;
	p_Params.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

	if (FAILED(p_Object->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &p_Params, 0, &p_Device)))
	{
		p_Object->Release();
		exit(4);
	}

	// Initialize ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	
	// Add Chinese font support
	static const ImWchar ranges[] = {
		0x0020, 0x00FF, // Basic Latin + Latin Supplement
		0x4E00, 0x9FFF, // CJK Unified Ideographs
		0,
	};
	ImFontConfig config;
	config.OversampleH = 2;
	config.OversampleV = 1;
	config.GlyphOffset.y = 1.0f;
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 16.0f, &config, ranges); // Microsoft YaHei
	io.Fonts->AddFontDefault();

	ImGui_ImplWin32_Init(hWnd);
	ImGui_ImplDX9_Init(p_Device);

	// Set ImGui style
	ImGuiStyle& style = ImGui::GetStyle();
	style.Colors[ImGuiCol_Text] = ImVec4(0.31f, 0.25f, 0.24f, 1.00f);
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
	style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.74f, 0.74f, 0.94f, 1.00f);
	style.Colors[ImGuiCol_Border] = ImVec4(0.50f, 0.50f, 0.50f, 0.60f);
	style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style.Colors[ImGuiCol_FrameBg] = ImVec4(0.62f, 0.70f, 0.72f, 0.56f);
	style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.95f, 0.33f, 0.14f, 0.47f);
	style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.97f, 0.31f, 0.13f, 0.81f);
	style.Colors[ImGuiCol_TitleBg] = ImColor(180,180,180);
	style.Colors[ImGuiCol_TitleBgActive] = ImColor(180, 180, 180);
	style.Colors[ImGuiCol_TitleBgCollapsed] = ImColor(180, 180, 180);
	style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.40f, 0.62f, 0.80f, 0.15f);
	style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.39f, 0.64f, 0.80f, 0.30f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.28f, 0.67f, 0.80f, 0.59f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.25f, 0.48f, 0.53f, 0.67f);
	style.Colors[ImGuiCol_CheckMark] = ImVec4(0.48f, 0.47f, 0.47f, 0.71f);
	style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.31f, 0.47f, 0.99f, 1.00f);
	style.Colors[ImGuiCol_Button] = ImVec4(1.00f, 0.79f, 0.18f, 0.78f);
	style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.42f, 0.82f, 1.00f, 0.81f);
	style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.72f, 1.00f, 1.00f, 0.86f);
	style.Colors[ImGuiCol_Header] = ImVec4(0.65f, 0.78f, 0.84f, 0.80f);
	style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.75f, 0.88f, 0.94f, 0.80f);
	style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.55f, 0.68f, 0.74f, 0.80f);
	style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.60f, 0.60f, 0.80f, 0.30f);
	style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.60f);
	style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
	style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(1.00f, 0.99f, 0.54f, 0.43f);
	style.Colors[ImGuiCol_PopupBg] = ImColor(255,255,255);
	style.Alpha = 1.0f;
	style.FrameRounding = 4;
	style.WindowTitleAlign = { 0.5,0.5 };
	style.IndentSpacing = 12.0f;
	p_Object->Release();
	return S_OK;
}

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

/**
 * Cleanup Direct3D resources
 */
inline void CleanuoD3D()
{
	if (p_Device != NULL)
	{
		p_Device->EndScene();
		p_Device->Release();
	}
	if (p_Object != NULL)
	{
		p_Object->Release();
	}
}

/**
 * Window message handler
 */
inline LRESULT CALLBACK WinProc(HWND hWnd, UINT Message, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, Message, wParam, lParam))
		return true;

	switch (Message)
	{
	case WM_DESTROY:
		CleanuoD3D();
		PostQuitMessage(0);
		exit(4);
		break;
	case WM_ACTIVATEAPP:
	{
		if (p_Device)
			p_Device->Reset(&p_Params);
	} break;
	case WM_SIZE:
		if (p_Device != NULL && wParam != SIZE_MINIMIZED)
		{
			ImGui_ImplDX9_InvalidateDeviceObjects();
			p_Params.BackBufferWidth = LOWORD(lParam);
			p_Params.BackBufferHeight = HIWORD(lParam);
			HRESULT hr = p_Device->Reset(&p_Params);
			if (hr == D3DERR_INVALIDCALL)
				exit(1);
			ImGui_ImplDX9_CreateDeviceObjects();
		}
		break;
	default:
		return DefWindowProc(hWnd, Message, wParam, lParam);
		break;
	}
	return 0;
}

inline MARGINS margin = { -1 }; // Window margin
inline std::string name = std::string(skCrypt("UnrealWindow")); // Game window class name

/**
 * Get window handle by process ID
 */
inline auto get_process_wnd(uint32_t pid) -> HWND
{
	std::pair<HWND, uint32_t> params = { 0, pid };
	BOOL bResult = EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
		auto pParams = (std::pair<HWND, uint32_t>*)(lParam);
		uint32_t processId = 0;

		if (GetWindowThreadProcessId(hwnd, reinterpret_cast<LPDWORD>(&processId)) && processId == pParams->second) {
			SetLastError((uint32_t)-1);
			pParams->first = hwnd;
			return FALSE;
		}

		return TRUE;

		}, (LPARAM)&params);

	if (!bResult && GetLastError() == -1 && params.first)
		return params.first;

	return NULL;
}

/**
 * Setup overlay window
 * Create transparent overlay window
 */
inline void SetupWindow()
{
	WNDCLASSEX wClass =
	{
		sizeof(WNDCLASSEX),
		0,
		WinProc,
		0,
		0,
		nullptr,
		LoadIcon(nullptr, IDI_APPLICATION),
		LoadCursor(nullptr, IDC_ARROW),
		nullptr,
		nullptr,
		TEXT(GetOverlayName().c_str()),
		LoadIcon(nullptr, IDI_APPLICATION)
	};

	if (!RegisterClassEx(&wClass))
		exit(1);

	CA2W unicodeStr(name.c_str());
	GameWnd = FindWindowW(unicodeStr, NULL);
	if (GameWnd)
	{
		GetClientRect(GameWnd, &GameRect);
		POINT xy;
		ClientToScreen(GameWnd, &xy);
		GameRect.left = xy.x;
		GameRect.top = xy.y;

		Width = GameRect.right + 2;
		Height = GameRect.bottom + 1;
	}
	else
	{
		// Test mode: Use desktop window or create standalone window
		GameWnd = GetDesktopWindow();
		GetClientRect(GameWnd, &GameRect);
		
		// Use screen dimensions for test mode
		InitScreenDimensions();
		Width = GetSystemMetrics(SM_CXSCREEN);
		Height = GetSystemMetrics(SM_CYSCREEN);
		GameRect.left = 0;
		GameRect.top = 0;
		GameRect.right = Width;
		GameRect.bottom = Height;
	}

	// Create overlay window
	MyWnd = CreateWindowExA(NULL, GetOverlayName().c_str(), GetOverlayName2().c_str(), WS_POPUP | WS_VISIBLE, GameRect.left, GameRect.top, Width, Height, NULL, NULL, 0, NULL);
	DwmExtendFrameIntoClientArea(MyWnd, &margin);
	SetWindowLong(MyWnd, GWL_EXSTYLE, WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW);
	ShowWindow(MyWnd, SW_SHOW);
	UpdateWindow(MyWnd);

	Sleep(1000);
}

using namespace ColorStructs;

/**
 * Draw line
 */
inline void DrawLine(int x1, int y1, int x2, int y2, D3DCOLOR color, int thickness)
{
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), color, thickness);
}

/**
 * Draw filled rectangle
 */
inline void DrawFilledRect(int x, int y, int w, int h, D3DCOLOR color)
{
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), color, 0, 0);
}

/**
 * Draw filled rectangle (ImColor version)
 */
inline void DrawFilledRect2(int x, int y, int w, int h, ImColor color)
{
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), color, 0, 0);
}

/**
 * Draw corner box
 */
inline void DrawCornerBox(float x, float y, float w, float h, const ImColor& color)
{
	// Top-left corner
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y), ImVec2(x + w / 4.f, y), color, 1);
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y), ImVec2(x, y + h / 4.f), color, 1);

	// Top-right corner
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y), ImVec2(x + w - w / 4.f, y), color, 1);
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y), ImVec2(x + w, y + h / 4.f), color, 1);

	// Bottom-left corner
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y + h), ImVec2(x + w / 4.f, y + h), color, 1);
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y + h), ImVec2(x, y + h - h / 4.f), color, 1);

	// Bottom-right corner
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y + h), ImVec2(x + w, y + h - h / 4.f), color, 1);
	ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y + h), ImVec2(x + w - w / 4.f, y + h), color, 1);
}

/**
 * Draw normal box
 */
inline void DrawNormalBox(int x, int y, int w, int h, int borderPx, ImColor color)
{
	DrawFilledRect2(x + borderPx, y, w, borderPx, color);
	DrawFilledRect2(x + w - w + borderPx, y, w, borderPx, color);
	DrawFilledRect2(x, y, borderPx, h, color);
	DrawFilledRect2(x, y + h - h + borderPx * 2, borderPx, h, color);
	DrawFilledRect2(x + borderPx, y + h + borderPx, w, borderPx, color);
	DrawFilledRect2(x + w - w + borderPx, y + h + borderPx, w, borderPx, color);
	DrawFilledRect2(x + w + borderPx, y, borderPx, h, color);
	DrawFilledRect2(x + w + borderPx, y + h - h + borderPx * 2, borderPx, h, color);
}

using namespace UE4Structs;

/**
 * Draw 2D box ESP
 */
inline auto Draw2DBox(FVector RootPosition, float Width, float Height, ImColor Colors) -> void
{
	if (Settings::Visuals::bFilled) {
		DrawFilledRect2(RootPosition.x - Width / 2, RootPosition.y - Height / 2, Width, Height, ImVec4(0,0,0, 0.50));
	}
	DrawNormalBox(RootPosition.x - Width / 2, RootPosition.y - Height / 2, Width, Height, Settings::Visuals::BoxWidth, Colors);
	DrawNormalBox(RootPosition.x - Width / 2 - 1, RootPosition.y - Height / 2 - 1, Width + 2, Height + 2, Settings::Visuals::BoxWidth, ImColor(0, 0, 0));
	DrawNormalBox(RootPosition.x - Width / 2 + 1, RootPosition.y - Height / 2 + 1 , Width - 2, Height- 2, Settings::Visuals::BoxWidth, ImColor(0, 0, 0));
}

/**
 * Draw rectangle border
 */
inline void DrawRect(int x, int y, int w, int h, D3DCOLOR color, int thickness)
{
	ImGui::GetForegroundDrawList()->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), color, 0, 0, thickness);
}

/**
 * Convert string to UTF-8 encoding
 */
inline std::string string_To_UTF8(const std::string& str)
{
    if (str.empty()) return std::string();
    
    int nwLen = ::MultiByteToWideChar(CP_ACP, 0, str.c_str(), -1, NULL, 0);
    if (nwLen <= 0) return std::string();
    
    std::vector<wchar_t> pwBuf(nwLen + 1, 0);
    ::MultiByteToWideChar(CP_ACP, 0, str.c_str(), static_cast<int>(str.length()), pwBuf.data(), nwLen);
    
    int nLen = ::WideCharToMultiByte(CP_UTF8, 0, pwBuf.data(), -1, NULL, NULL, NULL, NULL);
    if (nLen <= 0) return std::string();
    
    std::vector<char> pBuf(nLen + 1, 0);
    ::WideCharToMultiByte(CP_UTF8, 0, pwBuf.data(), nwLen, pBuf.data(), nLen, NULL, NULL);
    
    return std::string(pBuf.data());
}

/**
 * Draw text with stroke
 */
inline void DrawStrokeText(int x, int y, ImColor Color, const char* str)
{
	ImFont a;
	std::string utf_8_1 = std::string(str);
	std::string utf_8_2 = string_To_UTF8(utf_8_1);
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y - 1), IM_COL32_BLACK, utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y + 1), IM_COL32_BLACK, utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x - 1, y), IM_COL32_BLACK, utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x + 1, y), IM_COL32_BLACK, utf_8_2.c_str());
	ImGui::GetForegroundDrawList()->AddText(ImVec2(x, y), ImColor(255,255,255), utf_8_2.c_str());
}

/**
 * Draw outlined corner box ESP
 */
inline auto DrawOutlinedBox(FVector RootPosition, float Width, float Height, ImColor Color) -> void
{
	if (Settings::Visuals::bFilled) {
		DrawFilledRect2(RootPosition.x - Width / 2, RootPosition.y - Height / 2, Width, Height, ImVec4(0, 0, 0, 0.50));
	}

	DrawCornerBox(RootPosition.x - Width / 2, RootPosition.y - Height / 2, Width, Height, Color);
	DrawCornerBox(RootPosition.x - Width / 2 - 1, RootPosition.y - Height / 2 - 1, Width + 2 , Height +2, ImColor(0,0, 0));
	DrawCornerBox(RootPosition.x - Width / 2 + 1, RootPosition.y - Height / 2 + 1, Width-2, Height - 2, ImColor(0, 0, 0));
}

/**
 * Draw distance text
 */
inline auto DrawDistance(FVector Location, float Distance) -> void
{
	char dist[64];
	sprintf_s(dist, "%.fm", Distance);

	ImVec2 TextSize = ImGui::CalcTextSize(dist);
	DrawStrokeText(Location.x - TextSize.x / 2, Location.y - TextSize.y / 2, ImGui::GetColorU32({ 255, 255, 255, 255 }), dist);
}

/**
 * Draw player name label
 */
inline auto DrawPNL(FVector Location,float distance, std::string asgasg) -> void
{
	ImVec2 TextSize = ImGui::CalcTextSize(std::string(" " + asgasg).c_str());
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(Location.x - (TextSize.x * 0.6), Location.y - (TextSize.y * 0.6) - (distance * 0.1)), ImVec2(Location.x + (TextSize.x * 0.6) , Location.y + (TextSize.y * 0.6) - (distance * 0.1)), ImColor(96, 96, 96, 200));
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(Location.x - (TextSize.x * 0.6), Location.y - (TextSize.y * 0.6) - (distance * 0.1)), ImVec2(Location.x - (TextSize.x * 0.6) + 3, Location.y + (TextSize.y * 0.6) - (distance * 0.1)), ImColor(255,54,54, 240));
	DrawStrokeText(Location.x - TextSize.x / 2, Location.y - TextSize.y / 2 - (distance * 0.1), ImGui::GetColorU32({ 255, 255, 255, 255 }), std::string(" " + asgasg).c_str());
}

/**
 * Draw weapon name label
 */
inline auto DrawWPN(FVector Location, std::string asgasg) -> void
{
	ImVec2 TextSize = ImGui::CalcTextSize(std::string(" " + asgasg).c_str());
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(Location.x - (TextSize.x * 0.60), Location.y - (TextSize.y * 0.60)), ImVec2(Location.x + (TextSize.x * 0.60), Location.y + (TextSize.y * 0.60)), ImColor(96, 96, 96, 200));
	ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(Location.x - (TextSize.x * 0.60), Location.y - (TextSize.y * 0.60)), ImVec2(Location.x - (TextSize.x * 0.60) + 3, Location.y + (TextSize.y * 0.60)), ImColor(54, 255, 54, 240));
	DrawStrokeText(Location.x - TextSize.x / 2, Location.y - TextSize.y / 2, ImGui::GetColorU32({ 255, 255, 255, 255 }), std::string(" " + asgasg).c_str());
}

/**
 * Draw custom text
 */
inline auto DrawOzel(FVector Location, float Distance, std::string asgasg) -> void
{
	char dist[64];
	sprintf_s(dist, asgasg.c_str());

	ImVec2 TextSize = ImGui::CalcTextSize(dist);
	DrawStrokeText(Location.x - TextSize.x / 2, Location.y - TextSize.y / 2, ImGui::GetColorU32({ 255, 255, 0, 0 }), asgasg.c_str());
}

/**
 * Draw tracer line (from screen to target)
 */
inline auto DrawTracers(FVector Target, ImColor Color) -> void
{
	ImGui::GetForegroundDrawList()->AddLine(
		ImVec2(ScreenCenterX, linescreen),
		ImVec2(Target.x, Target.y),
		Color,
		0.1f
	);
}

/**
 * Draw new text (with size support)
 */
inline void DrawNewText(int x, int y, D3DCOLOR color, std::string str, int size)
{
	std::string utf_8_1 = std::string(str);
	std::string utf_8_2 = string_To_UTF8(utf_8_1);

	ImGui::GetForegroundDrawList()->AddText(NULL, size, ImVec2(x, y), color, utf_8_2.c_str());
}

/**
 * Draw centered text
 */
inline void TextCentered(int x, int y, D3DCOLOR color, std::string str, int size) {
	int textWidth = str.length();
	std::string utf_8_1 = std::string(str);
	std::string utf_8_2 = string_To_UTF8(utf_8_1);

	ImGui::GetForegroundDrawList()->AddText(NULL, size, ImVec2(x - (textWidth * (size / 4)), y), color, utf_8_2.c_str());
}

/**
 * Draw health bar
 * Gradient from red to green based on health
 */
inline auto DrawHealthBar(FVector RootPosition, float Width, float Height, float Health, float RelativeDistance, int health)-> void
{
	const float  multiplier = 2.55; // Color multiplier (100 * 2.55 = 255 max color value)
	int red = 255 - (health * multiplier);    // Red value (no health=max red, full health=no red)
	int green = health * multiplier;          // Green value (full health=max green, no health=no green)
	int blue = 0;                             // No blue
	int alpha = 255;                          // Max opacity

	auto HPBoxWidth = 0.5 / RelativeDistance;

	auto HPBox_X = RootPosition.x - Width / 2 - 5 - HPBoxWidth;
	auto HPBox_Y = RootPosition.y - Height / 2 + (Height - Height * (Health / 100));

	int HPBoxHeight = Height * (Health / 100);

	DrawFilledRect(HPBox_X, HPBox_Y, HPBoxWidth, HPBoxHeight, D3DCOLOR_ARGB(alpha, blue, green, red));
	DrawRect(HPBox_X - 1, HPBox_Y - 1, HPBoxWidth + 2, HPBoxHeight + 2, D3DCOLOR_ARGB(255, 0, 0, 0), 1);
}

/**
 * Draw outlined box ESP (line version)
 */
inline auto DrawOutlinedBox2(FVector RootPosition, float Width, float Height, ImColor Color) -> void
{
	float width = Width / 2;
	float height = Height / 2;
	DrawLine(RootPosition.x - width, RootPosition.y - height, RootPosition.x - width, RootPosition.y + height, Color, 1);
	DrawLine(RootPosition.x + width, RootPosition.y + height, RootPosition.x + width, RootPosition.y - height, Color, 1);
	DrawLine(RootPosition.x - width, RootPosition.y + height, RootPosition.x + width, RootPosition.y + height, Color, 1);
	DrawLine(RootPosition.x - width, RootPosition.y - height, RootPosition.x + width, RootPosition.y - height, Color, 1);
}
