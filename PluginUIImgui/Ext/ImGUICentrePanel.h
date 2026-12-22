// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_UI_IMGUI_CENTRE_PANEL
#define H_PLUGIN_UI_IMGUI_CENTRE_PANEL

namespace PluginUIImgui
{

/**中央区域面板：主窗口中心区域的空白占位控件。*/
class ImGUICentrePanel
{
public:
    ImGUICentrePanel() = default;

    /**以指定窗口标题绘制中央区域窗口(标题含 ### 唯一 ID 以支持多 tab)。*/
    void draw(const char* windowTitle);

    /**本帧是否刚从非激活变为激活(成为当前选中 tab)。*/
    bool isActivated() const;

    /**窗口是否仍处于打开状态(点击 tab 关闭按钮后为 false)。*/
    bool isOpen() const;

private:
    bool m_focusPending = true;
    bool m_open = true;
    bool m_wasActive = false;
    bool m_activated = false;
};

} // namespace PluginUIImgui

#endif // H_PLUGIN_UI_IMGUI_CENTRE_PANEL
