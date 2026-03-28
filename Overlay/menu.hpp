#pragma once
#include <Windows.h>
#include <string>
#include "../skStr.h"
#include "../Includes/Imgui/imgui.h"
#include "../Game/globals.hpp"
#include "../Game/cheat.hpp"
#include "render.hpp"

// 菜单状态变量
static bool color_page = false;        // 颜色编辑页面开关
static int active_tab = 0;             // 当前活动标签页
static std::string menuname = "";      // 菜单名称 (延迟初始化)

/**
 * 绘制菜单界面
 * 包含视觉设置和自瞄设置两个主要标签页
 */
auto drawmenu() -> void
{
	// 初始化随机菜单名称
	if (menuname.empty())
		menuname = randomisim(12);

	// 下拉选项数组
	const char* colorsss[] = { "Box [vis]" ,"Box [unvis]","Esp Line","Esp Head","Skeleton" ,"Item" };
	const char* linetype[] = { "Top" ,"Center","Bottom" };
	const char* boxtype[] = { "Corner" ,"2D","3D" };
	const char* aimbones[] = { "Head", "Pelvis", "Body" };
	const char* optKey[] = { "Left Click", "Right Click", "MClick", "Alt", "Ctrl", "Shift", "Mouse Button 4", "Mouse Button 5" };

	// INSERT键切换菜单显示
	if (GetAsyncKeyState(VK_INSERT) & 1)
		Settings::bMenu = !Settings::bMenu;
	
	if (Settings::bMenu)
	{
		// 创建主窗口
		std::string windowTitle = std::string(skCrypt("Sl (")) + menuname + std::string(skCrypt(")"));
		ImGui::Begin(windowTitle.c_str(), 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
		ImGui::SetWindowSize(windowTitle.c_str(), ImVec2(465, 455));

		ImGui::BeginTabBar("SettingsTabBar");

		// ========== 视觉设置标签页 ==========
		if (ImGui::BeginTabItem("Visuals")) {
			// 方框ESP和方向线
			ImGui::Checkbox(skCrypt("Box ESP"), &Settings::Visuals::bBox);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Direction Line"), &Settings::Visuals::bDirectline);
			ImGui::NewLine();
			ImGui::SameLine(40);
			ImGui::PushItemWidth(80);
			ImGui::Combo(skCrypt("##boxicin"), &selectedBox, boxtype, IM_ARRAYSIZE(boxtype));
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Head Circle"), &Settings::Visuals::bHeadBox);
			
			ImGui::NewLine();
			// 填充方框和距离显示
			ImGui::Checkbox(skCrypt("Fill Box"), &Settings::Visuals::bFilled);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Distance ESP"), &Settings::Visuals::bDistance);
			
			// 连线和名称ESP
			ImGui::Checkbox(skCrypt("Esp Line"), &Settings::Visuals::bSnaplines);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Name ESP"), &Settings::Visuals::bName);
			ImGui::NewLine();
			ImGui::SameLine(40);
			ImGui::PushItemWidth(80);
			ImGui::Combo(skCrypt("##lineicin"), &selectedLine, linetype, IM_ARRAYSIZE(linetype));
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Weapon ESP"), &Settings::Visuals::bWepName);
			
			// 物品ESP和生命值ESP
			ImGui::Checkbox(skCrypt("Dropped ESP"), &Settings::Visuals::bItem);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Health ESP"), &Settings::Visuals::bHealth);
			
			// 骨骼ESP和雷达ESP
			ImGui::Checkbox(skCrypt("Skeleton ESP"), &Settings::Visuals::bSkeleton);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Radar ESP"), &Settings::Visuals::bRadar);
			
			// 爆能器计时器和后坐力准星
			ImGui::Checkbox(skCrypt("Spike Timer"), &Settings::Visuals::bTimer);
			ImGui::SameLine(230);
			ImGui::Checkbox(skCrypt("Recoil Crosshair"), &Settings::Visuals::bCross);
			
			// 颜色编辑按钮
			if (ImGui::Button(skCrypt("Change Colors"), ImVec2(405, 85)))
			{
				color_page = !color_page;
			}
			ImGui::EndTabItem();
		}

		// ========== 自瞄设置标签页 ==========
		if (ImGui::BeginTabItem("Aimbot")) {
			ImGui::Checkbox(skCrypt("Aimbot"), &Settings::Visuals::Aimbott);
			ImGui::Checkbox(skCrypt("RCS"), &Settings::Visuals::RCSOpen);
			ImGui::Checkbox(skCrypt("Deathmatch Mode"), &Settings::Visuals::bDeathmatch);
			ImGui::Combo(skCrypt("##aimbones"), &Settings::Visuals::boneselect, aimbones, IM_ARRAYSIZE(aimbones));
			ImGui::Combo(skCrypt("##aimkeys"), &Settings::Visuals::keyselect, optKey, IM_ARRAYSIZE(optKey));
			ImGui::SliderFloat("Smooth", &Settings::Visuals::SmoothValue, 1.f, 10.f, "%.f");
			ImGui::SliderFloat("Fov", &Settings::Visuals::FovValue, 10.f, 20.f, "%.f");
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();

		ImGui::End();

		// ========== 颜色编辑窗口 ==========
		if (color_page)
		{
			ImGui::Begin(skCrypt("ColorEdit"), 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
			ImGui::SetWindowSize(skCrypt("ColorEdit"), ImVec2(300, 250));

			ImGui::Combo(skCrypt("##selectedcolor"), &selectedColor, colorsss, IM_ARRAYSIZE(colorsss));
			switch (selectedColor)
			{
			case 0:
				ImGui::ColorPicker3(skCrypt("EspBox Unvisible"), espcolor2, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			case 1:
				ImGui::ColorPicker3(skCrypt("EspBox Visible"), espcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			case 2:
				ImGui::ColorPicker3(skCrypt("EspLine Color"), espline, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			case 3:
				ImGui::ColorPicker3(skCrypt("HeadBox Color"), headcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			case 4:
				ImGui::ColorPicker3(skCrypt("Skeleton Color"), skeletoncolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			case 5:
				ImGui::ColorPicker3(skCrypt("Item Color"), itemcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
				break;
			}
			ImGui::End();
		}

		// 根据连线位置选择设置屏幕Y坐标
		if (selectedLine == 0)
			linescreen = 0;
		else if (selectedLine == 1)
			linescreen = Height / 2;
		else if (selectedLine == 2)
			linescreen = Height;
	}
}
