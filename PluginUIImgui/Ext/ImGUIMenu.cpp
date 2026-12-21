#include "ImGUIMenu.h"

#include <Document/EManager.h>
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

void ImGUIMenu::onNew()
{
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return;
    }

    EDocumentPtr document = manager->newDocument();
    ELOG_INFO("ImGUIMenu: New document created (%p)",
              static_cast<void*>(document.get()));
}

void ImGUIMenu::draw()
{
    // 步骤 1：临时放大菜单栏的上下内边距，让菜单栏高度更大。
    ImGuiStyle& style = ImGui::GetStyle();
    // 13px 字体 + 6.5px 上下 padding = 26px 菜单栏
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding,
        ImVec2(ImGUITheme::dp(10.0f), ImGUITheme::dp(6.5f)));

    // 步骤 2：开始主菜单栏；不可见时恢复样式并退出。
    if (!ImGui::BeginMainMenuBar())
    {
        ImGui::PopStyleVar();
        return;
    }

    // 步骤 3：绘制 File 菜单。
    if (ImGui::BeginMenu("File"))
    {
        if (UI::menuItem("New", UiIcon::New, "Ctrl+N"))
        {
            onNew();
        }
        if (UI::menuItem("Open", UiIcon::Open, "Ctrl+O"))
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

    // 步骤 4：绘制 Create 菜单。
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

    // 步骤 5：绘制 Windows 菜单(主面板显示/隐藏入口；当前仅 UI 勾选外观)。
    if (ImGui::BeginMenu("Windows"))
    {
        if (UI::menuItem("Tree", UiIcon::MenuTree, nullptr, m_showTree))
        {
            m_showTree = !m_showTree;
        }
        if (UI::menuItem("Property", UiIcon::MenuProperty, nullptr,
                         m_showProperty))
        {
            m_showProperty = !m_showProperty;
        }
        if (UI::menuItem("Log", UiIcon::MenuLog, nullptr, m_showLog))
        {
            m_showLog = !m_showLog;
        }
        ImGui::EndMenu();
    }

    // 步骤 6：绘制 Help 菜单。
    if (ImGui::BeginMenu("Help"))
    {
        if (UI::menuItem("About", UiIcon::Info))
        {
            ELOG_INFO("ImGUIMenu: About");
        }
        ImGui::EndMenu();
    }

    // 步骤 7：记录菜单栏实际高度，结束主菜单栏并恢复样式。
    s_menuBarHeight = ImGui::GetWindowSize().y;
    ImGui::EndMainMenuBar();
    ImGui::PopStyleVar();
}

} // namespace PluginUIImgui
