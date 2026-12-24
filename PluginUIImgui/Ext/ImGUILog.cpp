// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUILog.h"

#include "ImGUIFonts.h"
#include "ImGUIPanelWindow.h"
#include "ImGUITheme.h"
#include "ImGUIWidgets.h"

#include <ECommonDefines.h>
#include <FileInfo/EFileDialog.h>

#include "imgui.h"

#include <cctype>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>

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
    return tokens().chrome;
}

ImVec4 levelRowBg(const std::string& level)
{
    if (level == "WARN")
    {
        return withAlpha(tokens().warning, 0.07f);
    }
    if (level == "ERROR")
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

ImGUILog::ImGUILog() = default;

std::string ImGUILog::formatLine(const ELog::LogLine& line)
{
    char buffer[512] = {};
    std::snprintf(buffer, sizeof(buffer), "[%s][%s][%s]: %s",
                  line.time.c_str(), line.level.c_str(),
                  line.location.c_str(), line.message.c_str());
    return std::string(buffer);
}

void ImGUILog::copyVisible() const
{
    std::string text;
    for (const ELog::LogLine& line : m_logs)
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

void ImGUILog::saveToFile() const
{
    namespace fs = std::filesystem;

    // 先弹出系统文件夹选择对话框，让用户选择目标文件夹。
    const EString selectedDir =
        EFileDialog::getExistingDirectory("Select Log Output Folder", "");
    if (selectedDir.empty())
    {
        return; // 用户取消或对话框打开失败
    }
    const fs::path logDir = fs::u8path(selectedDir.c_str());

    char nameBuf[64] = {};
    time_t now = time(NULL);
    struct tm nowTm;
#ifdef _WIN32
    localtime_s(&nowTm, &now);
#else
    localtime_r(&now, &nowTm);
#endif
    strftime(nameBuf, sizeof(nameBuf), "EEditorLog_%Y%m%d_%H%M%S.log", &nowTm);

    const fs::path filePath = logDir / nameBuf;
    std::ofstream file(filePath, std::ios::out | std::ios::trunc);
    if (!file.is_open())
    {
        ELOG_ERROR("ImGUILog: open log file failed: %s",
                   filePath.u8string().c_str());
        return;
    }

    size_t savedCount = 0;
    for (const ELog::LogLine& line : m_logs)
    {
        const std::string formatted = formatLine(line);
        if (!containsIgnoreCase(formatted, m_filter))
        {
            continue;
        }
        file << formatted << '\n';
        ++savedCount;
    }
    file.close();

    ELOG_INFO("ImGUILog: saved %zu logs to %s",
              savedCount, filePath.u8string().c_str());
}

void ImGUILog::draw()
{
    // 步骤 1：创建 Log 面板窗口(窗口类去掉 tab 左侧菜单箭头)，
    // 并增量同步 ELog 新日志到本地缓存。
    setPanelWindowClass();
    ImGui::Begin("Log");
    const uint64_t previousGeneration = m_logGeneration;
    ELog::instance()->syncLogs(m_logGeneration, m_logCount, m_logs);
    if (m_logGeneration != previousGeneration)
    {
        // 日志被清空过：过滤缓存整体失效, 选中行也随旧索引失效。
        m_filteredIndices.clear();
        m_filterScannedCount = 0;
        m_selectedLogIndex = -1;
    }
    if (m_lastFilter != m_filter)
    {
        // 过滤词变化：重建过滤缓存。
        m_lastFilter = m_filter;
        m_filteredIndices.clear();
        m_filterScannedCount = 0;
    }
    const bool filtering = m_filter[0] != '\0';
    if (filtering)
    {
        // 仅扫描新追加的日志，增量维护过滤结果索引。
        for (size_t i = m_filterScannedCount; i < m_logs.size(); ++i)
        {
            const ELog::LogLine& line = m_logs[i];
            if (containsIgnoreCase(line.time, m_filter)
                || containsIgnoreCase(line.level, m_filter)
                || containsIgnoreCase(line.location, m_filter)
                || containsIgnoreCase(line.message, m_filter))
            {
                m_filteredIndices.push_back(i);
            }
        }
        m_filterScannedCount = m_logs.size();
    }

    // 步骤 2：绘制顶部操作按钮（清空、复制、自动滚动开关）。
    if (UI::iconButton("##logClear", UiIcon::Delete, "Clear All"))
    {
        ELog::instance()->clearLogs();
    }
    ImGui::SameLine();
    if (UI::iconButton("##logCopy", UiIcon::Copy, "Copy All"))
    {
        copyVisible();
    }
    ImGui::SameLine();
    if (UI::iconButton("##logSave", UiIcon::Save, "Save to File"))
    {
        saveToFile();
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
            ELog::instance()->clearLogs();
        }
        ImGui::EndPopup();
    }

    // 步骤 5：切换等宽字体，字号保持当前基础字号与树节点名称一致。
    ImFont* mono = ImGUIFonts::monoFont();
    if (mono != nullptr)
    {
        ImGui::PushFont(mono, 0.0f);
    }

    // 步骤 6：使用本地增量缓存 m_logs，以可缩放表格形式绘制日志
    // (列宽可拖动调整，超长 location 会被裁剪在所在列内，不会覆盖消息列)。
    const std::vector<ELog::LogLine>& logs = m_logs;
    const ImGuiTableFlags tableFlags =
        ImGuiTableFlags_BordersInnerV
        | ImGuiTableFlags_BordersInnerH
        | ImGuiTableFlags_Resizable
        | ImGuiTableFlags_ScrollY;

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,
                        ImVec2(dp(6.0f), dp(2.0f)));
    if (ImGui::BeginTable("##LogTable", 4, tableFlags, ImVec2(0.0f, 0.0f)))
    {
        ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed,
                                dp(84.0f));
        ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed,
                                dp(60.0f));
        ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthFixed,
                                dp(220.0f));
        ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        const bool atBottom =
            ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;
        const float badgeWidth = dp(52.0f);
        const float badgeHeight = ImGui::GetFontSize() + dp(2.0f);

        // 仅绘制当前可见范围内的行(ImGuiListClipper)，日志很多时避免逐帧遍历全部行。
        const size_t totalRows = filtering
            ? m_filteredIndices.size() : logs.size();
        bool clearRequested = false;
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(totalRows));
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                const size_t index = filtering
                    ? m_filteredIndices[static_cast<size_t>(row)]
                    : static_cast<size_t>(row);
                const ELog::LogLine& line = logs[index];

                ImGui::TableNextRow();
                const ImVec4 background = levelRowBg(line.level);
                if (background.w > 0.0f)
                {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                                           u32(background));
                }

                ImGui::TableSetColumnIndex(0);
                const ImVec2 timeCellPos = ImGui::GetCursorScreenPos();
                const float timeColumnWidth = ImGui::GetColumnWidth();
                ImGui::PushID(static_cast<int>(index));
                // 持久选中态: 左键点击选中该行(selected=true 由 ImGuiCol_Header 持续高亮,
                // 不会像悬停高亮那样在右键弹出菜单、鼠标离开行后消失)。
                const bool rowSelected =
                    (m_selectedLogIndex == static_cast<int>(index));
                // 选中行悬停时保持蓝色系高亮(主题的 HeaderHovered 是灰色, 直接盖掉选中色
                // 会让悬停看起来像"选中态消失"; 与属性面板 itemSelected 的做法一致)。
                if (rowSelected)
                {
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,
                                          tokens().selectionHover);
                }
                if (ImGui::Selectable("##row", rowSelected,
                                      ImGuiSelectableFlags_SpanAllColumns))
                {
                    m_selectedLogIndex = static_cast<int>(index);
                }
                if (rowSelected)
                {
                    ImGui::PopStyleColor();
                }
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
                {
                    // 右键菜单作用在该行上: 同时把选中切到该行, 弹层打开期间保持选中高亮。
                    m_selectedLogIndex = static_cast<int>(index);
                }
                const ImVec2 rowMax = ImGui::GetItemRectMax();

                if (ImGui::BeginPopupContextItem("##LogRowContext"))
                {
                    if (UI::menuItem("Copy Line", UiIcon::Copy))
                    {
                        const std::string formatted = formatLine(line);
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

                // Selectable 已占满整行高度，时间文字用 drawList 画在同一行内，
                // 避免再调用 TextUnformatted 后被排到 Selectable 下方单独成行。
                ImDrawList* rowDrawList = ImGui::GetWindowDrawList();
                rowDrawList->PushClipRect(
                    timeCellPos,
                    ImVec2(timeCellPos.x + timeColumnWidth, rowMax.y), true);
                rowDrawList->AddText(timeCellPos,
                                     u32(tokens().textSecondary),
                                     line.time.c_str());
                rowDrawList->PopClipRect();

                ImGui::TableSetColumnIndex(1);
                const ImVec2 badgePos = ImGui::GetCursorScreenPos();
                drawBadge(ImGui::GetWindowDrawList(), badgePos, line.level,
                          badgeWidth, badgeHeight);
                ImGui::Dummy(ImVec2(badgeWidth, badgeHeight));

                ImGui::TableSetColumnIndex(2);
                ImGui::PushStyleColor(ImGuiCol_Text, tokens().textSecondary);
                ImGui::TextUnformatted(line.location.c_str());
                ImGui::PopStyleColor();

                ImGui::TableSetColumnIndex(3);
                ImGui::PushStyleColor(ImGuiCol_Text, levelTextColor(line.level));
                ImGui::TextUnformatted(line.message.c_str());
                ImGui::PopStyleColor();

                ImGui::PopID();
                if (clearRequested)
                {
                    break;
                }
            }
            if (clearRequested)
            {
                break;
            }
        }

        // 步骤 7：处理遍历期间请求的清空操作。
        if (clearRequested)
        {
            ELog::instance()->clearLogs();
        }

        // 步骤 8：自动滚动到底部。
        if (m_autoScroll && atBottom)
        {
            ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();

    if (mono != nullptr)
    {
        ImGui::PopFont();
    }
    ImGui::End();
}

} // namespace PluginUIImgui
