// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_LOG_PANEL
#define H_PLUGIN_UI_IMGUI_LOG_PANEL

#include <string>
#include <vector>

namespace PluginUIImgui
{

/**日志面板(静态示例数据, 仅外观)。*/
class ImGUILogPanel
{
public:
    ImGUILogPanel();

    void draw();

private:
    struct LogLine
    {
        std::string time;
        std::string level;
        std::string location;
        std::string message;
    };

    static std::string formatLine(const LogLine& line);
    void copyVisible() const;

    std::vector<LogLine> m_lines;
    char m_filter[128] = {};
    bool m_autoScroll = true;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_LOG_PANEL
