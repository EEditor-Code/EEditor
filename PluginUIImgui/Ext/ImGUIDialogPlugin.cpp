// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIDialogPlugin.h"

#include <Plugin/EPluginLoader.h>
#include <ECommonDefines.h>

#include "imgui.h"
#include "imgui_md.h" // 插件详情 Markdown 渲染(imgui_md + md4c)
#include "ImGUITheme.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace PluginUIImgui
{

namespace
{

// "###" 后的部分为稳定唯一 ID, 前面 "Plugins" 作为窗口标题显示。
const char* kDialogTitle = "Plugins###EEditorPluginDialog";

} // namespace

/**插件详情 Markdown 渲染器: imgui_md 默认沿用当前字体与主题文本色, 这里仅屏蔽内嵌图片
 *  (imgui_md 的默认 get_image 会把字体图集纹理当作 100x50 的图片画出来)。*/
class PluginMarkdownRenderer : public imgui_md
{
public:
    bool get_image(image_info&) const override
    {
        return false; // 插件文档暂不支持内嵌图片, 直接忽略
    }
};

ImGUIDialogPlugin::ImGUIDialogPlugin()
    : m_markdown(std::make_unique<PluginMarkdownRenderer>())
{
}

ImGUIDialogPlugin::~ImGUIDialogPlugin() = default;

void ImGUIDialogPlugin::open()
{
    m_openRequested = true;
}

bool ImGUIDialogPlugin::isOpen() const
{
    return m_openRequested || m_visible;
}

void ImGUIDialogPlugin::draw()
{
    if (m_openRequested)
    {
        m_openRequested = false;
        m_visible = true;
        m_selectedIndex = 0;
        ImGui::OpenPopup(kDialogTitle);
    }
    if (!m_visible)
    {
        return;
    }

    // 模态对话框: 打开时居中、固定尺寸; 打开后允许拖动标题栏自由移动(位置只在 Appearing
    // 那帧强制居中, 之后不再每帧 SetNextWindowPos——否则拖动会被每帧拉回居中)。
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 dialogSize(ImGUITheme::dp(760.0f), ImGUITheme::dp(460.0f));
    ImGui::SetNextWindowSize(dialogSize, ImGuiCond_Always);
    ImGui::SetNextWindowPos(
        ImVec2(viewport->Pos.x + (viewport->Size.x - dialogSize.x) * 0.5f,
               viewport->Pos.y + (viewport->Size.y - dialogSize.y) * 0.5f),
        ImGuiCond_Appearing);

    if (!ImGui::BeginPopupModal(kDialogTitle, &m_visible,
                                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
    {
        // 被 Esc / 关闭按钮关掉后复位打开态。
        m_visible = false;
        return;
    }

    EPluginLoader* loader = EPluginLoader::instance();
    const size_t pluginCount = loader != nullptr ? loader->getPluginSize() : 0;
    if (m_selectedIndex < 0 || static_cast<size_t>(m_selectedIndex) >= pluginCount)
    {
        m_selectedIndex = pluginCount > 0 ? 0 : -1;
    }

    const ThemeColors& colors = ImGUITheme::tokens();

    // 顶部: 已加载插件数量。
    ImGui::TextUnformatted("Loaded plugins");
    ImGui::SameLine();
    ImGui::TextDisabled("(%zu)", pluginCount);
    ImGui::Spacing();

    // 布局: 左侧插件列表 + 右侧选中插件详情, 底部 Close 按钮。
    const float footerHeight = ImGui::GetFrameHeightWithSpacing();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float listWidth = std::max(avail.x * 0.36f, ImGUITheme::dp(150.0f));
    const float panelsHeight = std::max(avail.y - footerHeight, ImGUITheme::dp(40.0f));

    // 左侧: 插件列表(选中项高亮)。
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.panel);
    ImGui::BeginChild("##PluginList", ImVec2(listWidth, panelsHeight),
                      ImGuiChildFlags_Borders);
    if (pluginCount == 0)
    {
        ImGui::TextDisabled("No plugins");
    }
    for (size_t i = 0; i < pluginCount; ++i)
    {
        EPluginPtr plugin = loader->getPlugin(i);
        if (plugin == nullptr)
        {
            continue;
        }
        EString name = plugin->getName();
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(name.c_str(), static_cast<size_t>(m_selectedIndex) == i))
        {
            m_selectedIndex = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::SameLine();

    // 右侧: 选中插件详情(名称 / 描述 / 依赖)。
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.panel);
    ImGui::BeginChild("##PluginDetail", ImVec2(0.0f, panelsHeight),
                      ImGuiChildFlags_Borders);
    if (m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < pluginCount)
    {
        if (EPluginPtr plugin = loader->getPlugin(static_cast<size_t>(m_selectedIndex)))
        {
            EString name = plugin->getName();
            EString description = plugin->getDescription();
            EString markdown = plugin->getMarkdownDocument();

            ImGui::SeparatorText(name.c_str());

            // 插件详情: 优先用 imgui_md 渲染插件提供的 Markdown 文档(Resource/README.md);
            // 没有文档时退回纯文本描述。imgui_md 内部按 GetContentRegionAvail() 自动换行。
            if (!markdown.empty())
            {
                m_markdown->print(markdown.c_str(), markdown.c_str() + markdown.size());
            }
            else
            {
                ImGui::PushTextWrapPos(0.0f);
                if (!description.empty())
                {
                    ImGui::TextUnformatted(description.c_str());
                }
                else
                {
                    ImGui::TextDisabled("(no description)");
                }
                ImGui::PopTextWrapPos();
            }

            ImGui::Spacing();
            ImGui::TextDisabled("Dependencies");
            const std::vector<std::string>& dependencies = plugin->getDependencies();
            if (dependencies.empty())
            {
                ImGui::TextUnformatted("None");
            }
            else
            {
                for (const std::string& dependency : dependencies)
                {
                    ImGui::BulletText("%s", dependency.c_str());
                }
            }
        }
    }
    else
    {
        ImGui::TextDisabled("No plugin selected");
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    // 底部: Close 按钮右对齐。
    const float closeWidth = ImGUITheme::dp(88.0f);
    const float buttonX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - closeWidth;
    if (buttonX > ImGui::GetCursorPosX())
    {
        ImGui::SetCursorPosX(buttonX);
    }
    if (ImGui::Button("Close", ImVec2(closeWidth, 0.0f)))
    {
        m_visible = false;
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

} // namespace PluginUIImgui
