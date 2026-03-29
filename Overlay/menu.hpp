#pragma once
#include <Windows.h>
#include <string>
#include "../skStr.h"
#include "../Includes/imgui/imgui.h"
#include "../Game/globals.hpp"
#include "../Game/cheat.hpp"
#include "../Driver/driver.hpp"
#include "render.hpp"

using namespace Cheat;

static bool color_page = false;
static int active_tab = 0;
static std::string menuname = "";

auto drawmenu() -> void
{
if (menuname.empty())
menuname = randomisim(12);

static const char* colorsss[] = { "Box [vis]" ,"Box [unvis]","Esp Line","Esp Head","Skeleton" ,"Item" };
static const char* linetype[] = { "Top" ,"Center","Bottom" };
static const char* boxtype[] = { "Corner" ,"2D","3D" };
static const char* aimbones[] = { "Head", "Pelvis", "Body" };
static const char* optKey[] = { "Left Click", "Right Click", "MClick", "Alt", "Ctrl", "Shift", "Mouse Button 4", "Mouse Button 5" };

if (GetAsyncKeyState(VK_INSERT) & 1)
Settings::bMenu = !Settings::bMenu;

if (Settings::bMenu)
{
std::string windowTitle = std::string(skCrypt("VALORANT ")) + menuname;
ImGui::Begin(windowTitle.c_str(), 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
ImGui::SetWindowSize(windowTitle.c_str(), ImVec2(465, 455));

ImGui::BeginTabBar("SettingsTabBar");

if (ImGui::BeginTabItem(u8"视觉")) {
ImGui::Checkbox(u8"方框透视", &Settings::Visuals::bBox);
ImGui::SameLine(230);
ImGui::Checkbox(u8"方向线", &Settings::Visuals::bDirectline);
ImGui::NewLine();
ImGui::SameLine(40);
ImGui::PushItemWidth(80);
ImGui::Combo(skCrypt("##boxicin"), &selectedBox, boxtype, IM_ARRAYSIZE(boxtype));
ImGui::SameLine(230);
ImGui::Checkbox(u8"头部圆圈", &Settings::Visuals::bHeadBox);

ImGui::NewLine();
ImGui::Checkbox(u8"填充方框", &Settings::Visuals::bFilled);
ImGui::SameLine(230);
ImGui::Checkbox(u8"距离显示", &Settings::Visuals::bDistance);

ImGui::Checkbox(u8"射线线条", &Settings::Visuals::bSnaplines);
ImGui::SameLine(230);
ImGui::Checkbox(u8"名称显示", &Settings::Visuals::bName);
ImGui::NewLine();
ImGui::SameLine(40);
ImGui::PushItemWidth(80);
ImGui::Combo(skCrypt("##lineicin"), &selectedLine, linetype, IM_ARRAYSIZE(linetype));
ImGui::SameLine(230);
ImGui::Checkbox(u8"武器显示", &Settings::Visuals::bWepName);

ImGui::Checkbox(u8"掉落物品", &Settings::Visuals::bItem);
ImGui::SameLine(230);
ImGui::Checkbox(u8"血量显示", &Settings::Visuals::bHealth);

ImGui::Checkbox(u8"骨骼透视", &Settings::Visuals::bSkeleton);
ImGui::SameLine(230);
ImGui::Checkbox(u8"雷达显示", &Settings::Visuals::bRadar);

ImGui::Checkbox(u8"爆能器计时", &Settings::Visuals::bTimer);
ImGui::SameLine(230);
ImGui::Checkbox(u8"后坐力准星", &Settings::Visuals::bCross);

if (ImGui::Button(u8"更改颜色", ImVec2(405, 85)))
{
color_page = !color_page;
}
ImGui::EndTabItem();
}

if (ImGui::BeginTabItem(u8"自瞄")) {
ImGui::Checkbox(u8"自瞄开关", &Settings::Visuals::Aimbott);
ImGui::Checkbox(u8"后坐力控制", &Settings::Visuals::RCSOpen);
ImGui::Checkbox(u8"死亡竞赛模式", &Settings::Visuals::bDeathmatch);
ImGui::Combo(skCrypt("##aimbones"), &Settings::Visuals::boneselect, aimbones, IM_ARRAYSIZE(aimbones));
ImGui::Combo(skCrypt("##aimkeys"), &Settings::Visuals::keyselect, optKey, IM_ARRAYSIZE(optKey));
ImGui::SliderFloat(u8"平滑度", &Settings::Visuals::SmoothValue, 1.f, 10.f, "%.f");
ImGui::SliderFloat(u8"视野范围", &Settings::Visuals::FovValue, 10.f, 20.f, "%.f");
ImGui::EndTabItem();
}
ImGui::EndTabBar();

ImGui::End();

if (color_page)
{
ImGui::Begin(u8"颜色编辑", 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
ImGui::SetWindowSize(u8"颜色编辑", ImVec2(300, 250));

ImGui::Combo(skCrypt("##selectedcolor"), &selectedColor, colorsss, IM_ARRAYSIZE(colorsss));
switch (selectedColor)
{
case 0:
ImGui::ColorPicker3(u8"方框不可见", espcolor2, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
case 1:
ImGui::ColorPicker3(u8"方框可见", espcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
case 2:
ImGui::ColorPicker3(u8"射线颜色", espline, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
case 3:
ImGui::ColorPicker3(u8"头部颜色", headcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
case 4:
ImGui::ColorPicker3(u8"骨骼颜色", skeletoncolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
case 5:
ImGui::ColorPicker3(u8"物品颜色", itemcolor, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoInputs);
break;
}
ImGui::End();
}

if (selectedLine == 0)
linescreen = 0;
else if (selectedLine == 1)
linescreen = Height / 2;
else if (selectedLine == 2)
linescreen = Height;
}
}