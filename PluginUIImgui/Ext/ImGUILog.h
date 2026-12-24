// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_LOG_PANEL
#define H_PLUGIN_UI_IMGUI_LOG_PANEL

#include <log/log.h>

#include <cstdint>
#include <string>
#include <vector>

namespace PluginUIImgui
{

/**日志面板：展示 ELog 单例收集的日志信息。*/
class ImGUILog
{
public:
    ImGUILog();

    void draw();

private:
    static std::string formatLine(const ELog::LogLine& line);
    void copyVisible() const;
    void saveToFile() const;

    std::vector<ELog::LogLine> m_logs;
    std::vector<size_t> m_filteredIndices;
    std::string m_lastFilter;
    size_t m_filterScannedCount = 0;
    uint64_t m_logGeneration = 0;
    size_t m_logCount = 0;
    char m_filter[128] = {};
    bool m_autoScroll = true;
    int m_selectedLogIndex = -1; ///< 选中行的日志下标(m_logs 内索引); -1 表示无选中
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_LOG_PANEL
