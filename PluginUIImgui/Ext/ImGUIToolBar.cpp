#include "ImGUIToolBar.h"

#include <ECommonDefines.h>

#include "imgui.h"
#include "ImGUIMenu.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

namespace PluginUIImgui
{

float ImGUIToolBar::s_toolbarHeight = 0.0f;

namespace
{

int s_activeTool = 0; // 0=Select, 1=Move, 2=Rotate

} // namespace

ImGUIToolBar::ImGUIToolBar() = default;

ImGUIToolBar::~ImGUIToolBar() = default;

float ImGUIToolBar::toolbarHeight()
{
    return s_toolbarHeight;
}

void ImGUIToolBar::draw()
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImGuiStyle& style = ImGui::GetStyle();

    float menuBarHeight = ImGUIMenu::menuBarHeight();
    if (menuBarHeight <= 0.0f)
    {
        menuBarHeight = ImGUITheme::dp(26.0f);
    }

    const float barHeight = ImGUITheme::dp(32.0f);
    const float iconFontSize = 18.0f;
    const float separatorHeight = ImGUITheme::dp(20.0f);

    ImGui::SetNextWindowPos(ImVec2(
        viewport->Pos.x,
        viewport->Pos.y + menuBarHeight));
    ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, barHeight));

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoDocking
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoNavFocus
        | ImGuiWindowFlags_NoScrollbar
        | ImGuiWindowFlags_NoScrollWithMouse;

    // 顶部留 3px，使 26px 高的图标按钮在 32px 高的工具栏中垂直居中。
    ImGui::PushStyleVar(
        ImGuiStyleVar_WindowPadding,
        ImVec2(style.WindowPadding.x, ImGUITheme::dp(3.0f)));
    ImGui::PushStyleVar(
        ImGuiStyleVar_ItemSpacing,
        ImVec2(ImGUITheme::dp(4.0f), style.ItemSpacing.y));
    ImGui::Begin("##EEditorToolBar", nullptr, flags);
    s_toolbarHeight = ImGui::GetWindowSize().y;

    if (UI::iconButton("##toolbarNew", UiIcon::New, "New",
                       false, true, iconFontSize))
    {
        ELOG_INFO("ImGUIToolBar: New");
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarOpen", UiIcon::Open, "Open",
                       false, true, iconFontSize))
    {
        ELOG_INFO("ImGUIToolBar: Open");
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarSave", UiIcon::Save, "Save",
                       false, true, iconFontSize))
    {
        ELOG_INFO("ImGUIToolBar: Save");
    }

    UI::verticalSeparator(separatorHeight);

    if (UI::iconButton("##toolbarSelect", UiIcon::Select, "Select",
                       s_activeTool == 0, true, iconFontSize))
    {
        s_activeTool = 0;
        ELOG_INFO("ImGUIToolBar: Select");
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarMove", UiIcon::Move, "Move",
                       s_activeTool == 1, true, iconFontSize))
    {
        s_activeTool = 1;
        ELOG_INFO("ImGUIToolBar: Move");
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarRotate", UiIcon::Rotate, "Rotate",
                       s_activeTool == 2, true, iconFontSize))
    {
        s_activeTool = 2;
        ELOG_INFO("ImGUIToolBar: Rotate");
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace PluginUIImgui
