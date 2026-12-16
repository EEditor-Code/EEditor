// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUILogPanel.h"

#include "ImGUIFonts.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include "imgui.h"

#include <cctype>
#include <cfloat>
#include <cstdio>
#include <cstring>

namespace PluginUIImgui
{

namespace
{

using namespace ImGUITheme;

bool containsIgnoreCase(const std::string& text, const char* needle)
{
    if (needle == nullptr || *needle == '\0')
    {
        return true;
    }
    const size_t needleLen = std::strlen(needle);
    if (needleLen > text.size())
    {
        return false;
    }
    for (size_t pos = 0; pos + needleLen <= text.size(); ++pos)
    {
        bool match = true;
        for (size_t i = 0; i < needleLen; ++i)
        {
            const char a = static_cast<char>(std::tolower(
                static_cast<unsigned char>(text[pos + i])));
            const char b = static_cast<char>(std::tolower(
                static_cast<unsigned char>(needle[i])));
            if (a != b)
            {
                match = false;
                break;
            }
        }
        if (match)
        {
            return true;
        }
    }
    return false;
}

ImVec4 levelTextColor(const std::string& level)
{
    if (level == "DEBUG")
    {
        return tokens().textSecondary;
    }
    if (level == "WARN")
    {
        return tokens().warning;
    }
    if (level == "ERROR")
    {
        return tokens().error;
    }
    if (level == "FATAL")
    {
        return ImVec4(1.0f, 0.42f, 0.42f, 1.0f);
    }
    return tokens().text;
}

ImVec4 levelBadgeBg(const std::string& level)
{
    if (level == "DEBUG")
    {
        return tokens().elevated;
    }
    if (level == "WARN")
    {
        return ImVec4(0.227f, 0.192f, 0.110f, 0.85f);
    }
    if (level == "ERROR")
    {
        return ImVec4(0.227f, 0.125f, 0.125f, 0.9f);
    }
    if (level == "FATAL")
    {
        return ImVec4(0.353f, 0.102f, 0.102f, 1.0f);
    }
    return tokens().chrome;
}

ImVec4 levelRowBg(const std::string& level)
{
    if (level == "WARN")
    {
        return withAlpha(tokens().warning, 0.07f);
    }
    if (level == "ERROR" || level == "FATAL")
    {
        return withAlpha(tokens().error, 0.10f);
    }
    return ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
}

void drawBadge(ImDrawList* drawList, const ImVec2& pos,
               const std::string& level, float width, float height)
{
    drawList->AddRectFilled(
        pos, ImVec2(pos.x + width, pos.y + height),
        u32(levelBadgeBg(level)), dp(3.0f));
    const ImVec2 textSize = ImGui::CalcTextSize(level.c_str());
    drawList->AddText(
        ImVec2(pos.x + (width - textSize.x) * 0.5f,
               pos.y + (height - textSize.y) * 0.5f),
        u32(levelTextColor(level)), level.c_str());
}

} // namespace

ImGUILogPanel::ImGUILogPanel()
{
    m_lines = {
        {"09:12:01", "INFO", "main.cpp:19 main", "ExeUI started"},
        {"09:12:01", "INFO", "EPluginLoader.cpp:135 loadLibrary", "Load library PluginTemplated.dll"},
        {"09:12:01", "INFO", "EPluginLoader.cpp:135 loadLibrary", "Load library PluginUIImguid.dll"},
        {"09:12:01", "DEBUG", "ImGUIMainWindow.cpp:335 initialize", "DPI scale=1.00, client=1280x720"},
        {"09:12:01", "INFO", "ImGUIFonts.cpp:89 load", "UI 13px + icons yes + mono yes"},
        {"09:12:02", "WARN", "EFileInfo.cpp:204 getWritableDataDir", "fallback to user data directory"},
        {"09:12:03", "DEBUG", "ImGUIMainWindow.cpp:621 drawDockSpace", "default dock layout applied"},
        {"09:12:05", "INFO", "EPluginTemplate.cpp:28 registThis", "i18n entries=2"},
        {"09:12:06", "ERROR", "EItem.cpp:103 addChild", "cannot add an ancestor as a child"},
        {"09:12:07", "INFO", "main.cpp:40 main", "ExeUI main loop started"},
        {"09:12:09", "FATAL", "Demo.cpp:1 demo", "example fatal entry (demo only)"},
        {"09:12:10", "WARN", "Demo.cpp:2 demo", "example warning entry (demo only)"},
    };
}

std::string ImGUILogPanel::formatLine(const LogLine& line)
{
    char buffer[512] = {};
    std::snprintf(buffer, sizeof(buffer), "[%s][%s][%s]: %s",
                  line.time.c_str(), line.level.c_str(),
                  line.location.c_str(), line.message.c_str());
    return std::string(buffer);
}

void ImGUILogPanel::copyVisible() const
{
    std::string text;
    for (const LogLine& line : m_lines)
    {
        const std::string formatted = formatLine(line);
        if (containsIgnoreCase(formatted, m_filter))
        {
            text += formatted;
            text += '\n';
        }
    }
    ImGui::SetClipboardText(text.c_str());
}

void ImGUILogPanel::draw()
{
    // 步骤 1：创建 Log 面板窗口。
    ImGui::Begin("Log");

    // 步骤 2：绘制顶部操作按钮（清空、复制、自动滚动开关）。
    if (UI::iconButton("##logClear", UiIcon::Delete, "Clear"))
    {
        m_lines.clear();
    }
    ImGui::SameLine();
    if (UI::iconButton("##logCopy", UiIcon::Copy, "Copy"))
    {
        copyVisible();
    }
    ImGui::SameLine();
    if (UI::iconButton("##logAuto", UiIcon::AutoScroll, "Auto-scroll",
                       m_autoScroll))
    {
        m_autoScroll = !m_autoScroll;
    }

    // 步骤 3：绘制日志过滤搜索框。
    UI::searchField("##LogFilter", m_filter,
                    IM_ARRAYSIZE(m_filter), "Filter...");

    // 步骤 4：绘制窗口空白区域右键菜单。
    if (ImGui::BeginPopupContextWindow(
            "##LogContext", ImGuiPopupFlags_MouseButtonRight))
    {
        if (UI::menuItem("Clear", UiIcon::Close))
        {
            m_lines.clear();
        }
        ImGui::EndPopup();
    }

    // 步骤 5：切换等宽字体，并创建可滚动的日志列表子区域。
    ImFont* mono = ImGUIFonts::monoFont();
    if (mono != nullptr)
    {
        ImGui::PushFont(mono, 12.0f);
    }

    ImGui::BeginChild("##LogScroll", ImVec2(0.0f, 0.0f),
                      ImGuiChildFlags_None,
                      ImGuiWindowFlags_HorizontalScrollbar);

    const bool atBottom =
        ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;
    const float rowHeight = ImGui::GetFontSize() + dp(6.0f);
    const float timeWidth = dp(74.0f);
    const float badgeWidth = dp(52.0f);
    const float locationWidth = dp(196.0f);
    const float columnGap = dp(8.0f);
    const float badgeHeight = ImGui::GetFontSize() + dp(2.0f);

    // 步骤 6：逐行遍历日志，过滤后绘制行背景、选择区域、右键菜单及时间/级别/位置/内容列。
    bool clearRequested = false;
    for (size_t index = 0; index < m_lines.size(); ++index)
    {
        const LogLine& line = m_lines[index];
        const std::string formatted = formatLine(line);
        if (!containsIgnoreCase(formatted, m_filter))
        {
            continue;
        }

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();
        const float rowWidth = ImGui::GetContentRegionAvail().x;
        const ImVec4 background = levelRowBg(line.level);
        if (background.w > 0.0f)
        {
            drawList->AddRectFilled(
                rowStart, ImVec2(rowStart.x + rowWidth, rowStart.y + rowHeight),
                u32(background));
        }

        ImGui::PushID(static_cast<int>(index));
        ImGui::Selectable("##row", false,
                          ImGuiSelectableFlags_None,
                          ImVec2(0.0f, rowHeight));

        if (ImGui::BeginPopupContextItem("##LogRowContext"))
        {
            if (UI::menuItem("Copy Line", UiIcon::Copy))
            {
                ImGui::SetClipboardText(formatted.c_str());
            }
            if (UI::menuItem("Filter this Level", UiIcon::Filter))
            {
                std::snprintf(m_filter, sizeof(m_filter), "%s",
                              line.level.c_str());
            }
            ImGui::Separator();
            if (UI::menuItem("Clear", UiIcon::Delete))
            {
                clearRequested = true;
            }
            ImGui::EndPopup();
        }

        const ImVec2 textPos(
            rowStart.x + dp(6.0f),
            rowStart.y + (rowHeight - ImGui::GetFontSize()) * 0.5f);

        char timeText[32] = {};
        std::snprintf(timeText, sizeof(timeText), "[%s]", line.time.c_str());
        drawList->AddText(textPos, u32(tokens().textSecondary), timeText);

        const float badgeX = textPos.x + timeWidth;
        drawBadge(drawList,
                  ImVec2(badgeX,
                         rowStart.y + (rowHeight - badgeHeight) * 0.5f),
                  line.level, badgeWidth, badgeHeight);

        const float locationX = badgeX + badgeWidth + columnGap;
        drawList->AddText(ImVec2(locationX, textPos.y),
                          u32(tokens().textSecondary),
                          line.location.c_str());

        const float messageX = locationX + locationWidth + columnGap;
        drawList->AddText(ImVec2(messageX, textPos.y),
                          u32(levelTextColor(line.level)),
                          line.message.c_str());

        ImGui::PopID();
        if (clearRequested)
        {
            break;
        }
    }
    // 步骤 7：处理遍历期间请求的清空操作。
    if (clearRequested)
    {
        m_lines.clear();
    }

    // 步骤 8：自动滚动到底部，并恢复字体/关闭子区域与面板窗口。
    if (m_autoScroll && atBottom)
    {
        ImGui::SetScrollHereY(1.0f);
    }

    ImGui::EndChild();
    if (mono != nullptr)
    {
        ImGui::PopFont();
    }
    ImGui::End();
}

} // namespace PluginUIImgui
