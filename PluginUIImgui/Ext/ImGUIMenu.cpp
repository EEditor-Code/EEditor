#include "ImGUIMenu.h"

#include <Command/ECmdManager.h>
#include <Document/EDocument.h>
#include <Document/EManager.h>
#include <ECommonDefines.h>
#include <FileInfo/EFileDialog.h>

#include <stack>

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

void ImGUIMenu::onOpen()
{
    openCurrentDocument();
}

bool ImGUIMenu::openCurrentDocument()
{
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return false;
    }
    EDocumentPtr document = manager->getCurrentDocument();
    if (document == nullptr)
    {
        ELOG_INFO("ImGUIMenu: Open ignored: no current document");
        return false;
    }

    // 打开路径由系统选择文件对话框选择; 取消返回空串。
    const EString filePath = EFileDialog::getOpenFileName(
        "Open EEditor Document",
        EString(),
        "EEditor Document (*.eec);;All Files (*.*)");
    if (filePath.empty())
    {
        ELOG_INFO("ImGUIMenu: Open cancelled by user");
        return false;
    }

    if (!document->readFromFile(filePath))
    {
        ELOG_ERROR("ImGUIMenu: Failed to open document: %s", filePath.c_str());
        return false;
    }
    ELOG_INFO("ImGUIMenu: Document opened: %s", filePath.c_str());
    return true;
}

void ImGUIMenu::onSave()
{
    saveCurrentDocument();
}

bool ImGUIMenu::saveCurrentDocument()
{
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return false;
    }
    EDocumentPtr document = manager->getCurrentDocument();
    if (document == nullptr)
    {
        ELOG_INFO("ImGUIMenu: Save ignored: no current document");
        return false;
    }

    // 保存路径由系统保存文件对话框选择; 取消返回空串。
    const EString filePath = EFileDialog::getSaveFileName(
        "Save EEditor Document",
        EString(),
        "EEditor Document (*.eec);;All Files (*.*)",
        "document.eec");
    if (filePath.empty())
    {
        ELOG_INFO("ImGUIMenu: Save cancelled by user");
        return false;
    }

    if (!document->saveToFile(filePath))
    {
        ELOG_ERROR("ImGUIMenu: Failed to save document: %s", filePath.c_str());
        return false;
    }
    ELOG_INFO("ImGUIMenu: Document saved: %s", filePath.c_str());
    return true;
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
            onOpen();
        }
        if (UI::menuItem("Save", UiIcon::Save, "Ctrl+S"))
        {
            onSave();
        }
        ImGui::Separator();
        if (UI::menuItem("Exit", UiIcon::Close, "Alt+F4"))
        {
            ELOG_INFO("ImGUIMenu: Exit");
        }
        ImGui::EndMenu();
    }

    // 步骤 4：绘制 Edit 菜单(位于 File 右侧)：Undo / Redo。
    if (ImGui::BeginMenu("Edit"))
    {
        // open 版 LibCommon 暂无命令栈(ECmdManager)，先按占位日志处理，接入后改调 undo/redo。
        if (UI::menuItem("Undo", UiIcon::Undo, "Ctrl+Z"))
        {
            ELOG_INFO("ImGUIMenu: Undo");
        }
        if (UI::menuItem("Redo", UiIcon::Redo, "Ctrl+Y"))
        {
            ELOG_INFO("ImGUIMenu: Redo");
        }
        // Undo stack: 悬停弹出右侧子菜单, 按栈顶到栈底列出 undo 历史命令描述。
        if (ImGui::BeginMenu("Undo Stack"))
        {
            std::stack<ECmdPtr> undoStack;
            ECmdManager* cmdManager = ECmdManager::instance();
            if (cmdManager != nullptr)
            {
                undoStack = cmdManager->getUndoCmdStack();
            }
            if (undoStack.empty())
            {
                ImGui::MenuItem("Empty", nullptr, false, false);
            }
            else
            {
                while (!undoStack.empty())
                {
                    ECmdPtr cmd = undoStack.top();
                    undoStack.pop();
                    if (cmd == nullptr)
                    {
                        continue;
                    }
                    const EString description = cmd->getDescription();
                    ImGui::MenuItem(description.c_str(), nullptr, false, false);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }

    // 步骤 5：绘制 Windows 菜单(控制主面板显示/隐藏，并提供恢复默认布局入口)。
    if (ImGui::BeginMenu("Windows"))
    {
        if (UI::menuItem("Tree", UiIcon::MenuTree, nullptr, m_showTree))
        {
            m_showTree = !m_showTree;
            notifyVisibilityChanged();
        }
        if (UI::menuItem("Property", UiIcon::MenuProperty, nullptr,
                         m_showProperty))
        {
            m_showProperty = !m_showProperty;
            notifyVisibilityChanged();
        }
        if (UI::menuItem("Log", UiIcon::MenuLog, nullptr, m_showLog))
        {
            m_showLog = !m_showLog;
            notifyVisibilityChanged();
        }
        ImGui::Separator();
        if (UI::menuItem("Reset Layout", UiIcon::Reset))
        {
            // 重置布局时把所有面板恢复显示，并按默认布局重新停靠。
            m_showTree = true;
            m_showProperty = true;
            m_showLog = true;
            notifyVisibilityChanged();
            if (m_onResetLayout.has_target())
            {
                m_onResetLayout();
            }
        }
        ImGui::EndMenu();
    }

    // 步骤 6：绘制 Setting 菜单(位于 Windows 右侧)；Plugins 打开插件列表对话框。
    if (ImGui::BeginMenu("Setting"))
    {
        if (UI::menuItem("Plugins", UiIcon::Settings))
        {
            m_pluginDialog.open();
        }
        ImGui::EndMenu();
    }

    // 步骤 7：绘制 Help 菜单。
    if (ImGui::BeginMenu("Help"))
    {
        if (UI::menuItem("About", UiIcon::Info))
        {
            ELOG_INFO("ImGUIMenu: About");
        }
        ImGui::EndMenu();
    }

    // 步骤 8：绘制插件对话框。必须在主菜单栏窗口的 ID 作用域内调用(与 OpenPopup 的 ID 作用域
    // 一致)，且不能放进 BeginMenu 块里——菜单点击后立即收起, 后续帧就画不到对话框了。
    m_pluginDialog.draw();

    // 步骤 9：记录菜单栏实际高度，结束主菜单栏并恢复样式。
    s_menuBarHeight = ImGui::GetWindowSize().y;
    ImGui::EndMainMenuBar();
    ImGui::PopStyleVar();
}

void ImGUIMenu::setOnVisibilityChanged(const EDelegate<void()>& delegate)
{
    m_onVisibilityChanged = delegate;
}

void ImGUIMenu::setOnResetLayout(const EDelegate<void()>& delegate)
{
    m_onResetLayout = delegate;
}

bool ImGUIMenu::isShowTree() const
{
    return m_showTree;
}

bool ImGUIMenu::isShowProperty() const
{
    return m_showProperty;
}

bool ImGUIMenu::isShowLog() const
{
    return m_showLog;
}

void ImGUIMenu::notifyVisibilityChanged()
{
    if (m_onVisibilityChanged.has_target())
    {
        m_onVisibilityChanged();
    }
}

} // namespace PluginUIImgui
