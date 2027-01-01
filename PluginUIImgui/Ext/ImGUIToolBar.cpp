#include "ImGUIToolBar.h"

#include <Command/ECmdManager.h>
#include <Document/EManager.h>
#include <ECommonDefines.h>

#include "imgui.h"
#include "ImGUIActionHooks.h"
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
    // 步骤 1：获取主视口、样式和菜单栏高度，准备工具栏尺寸。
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

    // 步骤 2：将工具栏窗口定位到菜单栏正下方，宽度占满主视口。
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

    // 步骤 3：压缩工具栏内边距和按钮间距，使图标按钮单行居中显示。
    // 顶部留 3px，使 26px 高的图标按钮在 32px 高的工具栏中垂直居中。
    ImGui::PushStyleVar(
        ImGuiStyleVar_WindowPadding,
        ImVec2(style.WindowPadding.x, ImGUITheme::dp(3.0f)));
    ImGui::PushStyleVar(
        ImGuiStyleVar_ItemSpacing,
        ImVec2(ImGUITheme::dp(4.0f), style.ItemSpacing.y));
    ImGui::Begin("##EEditorToolBar", nullptr, flags);
    s_toolbarHeight = ImGui::GetWindowSize().y;

    // 步骤 4：绘制文件操作按钮。
    if (UI::iconButton("##toolbarNew", UiIcon::New, "New",
                       false, true, iconFontSize))
    {
        EManager* manager = EManager::instance();
        if (manager != nullptr)
        {
            EDocumentPtr document = manager->newDocument();
            ELOG_INFO("ImGUIToolBar: New document created (%p)",
                      static_cast<void*>(document.get()));
        }
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarOpen", UiIcon::Open, "Open",
                       false, true, iconFontSize))
    {
        ImGUIMenu::openCurrentDocument();
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarSave", UiIcon::Save, "Save",
                       false, true, iconFontSize))
    {
        ImGUIMenu::saveCurrentDocument();
    }
    // 保存按钮右侧：Undo / Redo（按命令栈是否为空决定按钮启用状态）。
    ECmdManager* cmdManager = ECmdManager::instance();
    const bool undoEnabled = cmdManager->getUndoCmdCount() > 0;
    const bool redoEnabled = cmdManager->getRedoCmdCount() > 0;
    ImGui::SameLine();
    if (UI::iconButton("##toolbarUndo", UiIcon::Undo, "Undo",
                       false, undoEnabled, iconFontSize))
    {
        cmdManager->undoOnce();
    }
    ImGui::SameLine();
    if (UI::iconButton("##toolbarRedo", UiIcon::Redo, "Redo",
                       false, redoEnabled, iconFontSize))
    {
        cmdManager->redoOnce();
    }

    // 步骤 5：绘制分隔线以及 Select/Move/Rotate 工具模式按钮。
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

    // 步骤 5.5：Web 编辑动作（仅在 ExeWeb 注册钩子后显示）。
    const WebEditingHooks& hooks = webEditingHooks();
    if (hooks.valid())
    {
        UI::verticalSeparator(separatorHeight);
        const bool picking = hooks.isPicking && hooks.isPicking();
        if (picking)
        {
            ImGui::PushStyleColor(ImGuiCol_Button,
                                  ImVec4(0.22f, 0.58f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                                  ImVec4(0.30f, 0.64f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                                  ImVec4(0.22f, 0.58f, 1.0f, 1.0f));
        }
        if (ImGui::Button(picking ? "Stop Pick" : "Pick"))
        {
            if (hooks.togglePick)
            {
                hooks.togglePick();
            }
        }
        if (picking)
        {
            ImGui::PopStyleColor(3);
        }
        ImGui::SetItemTooltip(
            "Pick an element in the preview to locate its parameter");
        ImGui::SameLine();
        if (ImGui::Button("Apply"))
        {
            if (hooks.apply)
            {
                hooks.apply();
            }
        }
        ImGui::SetItemTooltip("Write config, tokens.css and content/home.json");
        ImGui::SameLine();
        if (ImGui::Button("Reload"))
        {
            if (hooks.reload)
            {
                hooks.reload();
            }
        }
        ImGui::SetItemTooltip("Reload schema/config from the daemon");
        if (hooks.statusText)
        {
            ImGui::SameLine();
            const std::string status = hooks.statusText();
            ImGui::TextDisabled("%s", status.c_str());
        }
    }

    // 步骤 6：结束工具栏窗口并恢复样式。
    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace PluginUIImgui
