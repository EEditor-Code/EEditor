#include "ImGUIMenu.h"

#include <ECommonDefines.h>

#include "imgui.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

namespace PluginUIImgui
{

float ImGUIMenu::s_menuBarHeight = 0.0f;

ImGUIMenu::ImGUIMenu() = default;

ImGUIMenu::~ImGUIMenu() = default;

float ImGUIMenu::menuBarHeight()
{
    return s_menuBarHeight;
}

void ImGUIMenu::draw()
{
    ImGuiStyle& style = ImGui::GetStyle();
    // 13px 字体 + 6.5px 上下 padding = 26px 菜单栏
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding,
        ImVec2(ImGUITheme::dp(10.0f), ImGUITheme::dp(6.5f)));

    if (!ImGui::BeginMainMenuBar())
    {
        ImGui::PopStyleVar();
        return;
    }

    if (ImGui::BeginMenu("File"))
    {
        if (UI::menuItem("New", UiIcon::New, "Ctrl+N"))
        {
            ELOG_INFO("ImGUIMenu: New");
        }
        if (UI::menuItem("Open...", UiIcon::Open, "Ctrl+O"))
        {
            ELOG_INFO("ImGUIMenu: Open");
        }
        if (UI::menuItem("Save", UiIcon::Save, "Ctrl+S"))
        {
            ELOG_INFO("ImGUIMenu: Save");
        }
        ImGui::Separator();
        if (UI::menuItem("Exit", UiIcon::Close, "Alt+F4"))
        {
            ELOG_INFO("ImGUIMenu: Exit");
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Create"))
    {
        if (UI::menuItem("Box", UiIcon::Box))
        {
            ELOG_INFO("ImGUIMenu: Create Box");
        }
        if (UI::menuItem("Sphere", UiIcon::Circle))
        {
            ELOG_INFO("ImGUIMenu: Create Sphere");
        }
        if (UI::menuItem("Cylinder", UiIcon::Cylinder))
        {
            ELOG_INFO("ImGUIMenu: Create Cylinder");
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help"))
    {
        if (UI::menuItem("About", UiIcon::Info))
        {
            ELOG_INFO("ImGUIMenu: About");
        }
        ImGui::EndMenu();
    }

    s_menuBarHeight = ImGui::GetWindowSize().y;
    ImGui::EndMainMenuBar();
    ImGui::PopStyleVar();
}

} // namespace PluginUIImgui
