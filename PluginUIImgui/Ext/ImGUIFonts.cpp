// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIFonts.h"

#include <ECommonDefines.h>
#include <PluginUIImguiResource_autogen.h>

namespace PluginUIImgui
{

namespace ImGUIFonts
{

namespace
{

bool s_loaded = false;
bool s_hasIcons = false;
ImFont* s_monoFont = nullptr;
ImFont* s_treeFont = nullptr;

} // namespace

bool load()
{
    if (s_loaded)
    {
        return true;
    }
    s_loaded = true;

    // 静态持有：ImGui 1.92+ 要求字体源数据在 atlas 整个生命周期内有效。
    static EResource s_uiFont = PluginUIImgui_getResource("uiFont.ttf");
    static EResource s_icons = PluginUIImgui_getResource("uiIcons.ttf");
    static EResource s_mono = PluginUIImgui_getResource("uiMono.ttf");

    ImGuiIO& io = ImGui::GetIO();

    ImFontConfig textConfig;
    textConfig.FontDataOwnedByAtlas = false;
    textConfig.OversampleH = 2;
    textConfig.OversampleV = 2;

    ImFont* body = nullptr;
    if (s_uiFont.isValid())
    {
        body = io.Fonts->AddFontFromMemoryTTF(
            s_uiFont.data.data(), static_cast<int>(s_uiFont.data.size()),
            13.0f, &textConfig);
    }
    if (body == nullptr)
    {
        ELOG_WARN("ImGUIFonts: uiFont.ttf unavailable, fallback to ImGui default font");
        body = io.Fonts->AddFontDefault();
    }

    if (body != nullptr && s_icons.isValid())
    {
        ImFontConfig iconConfig;
        iconConfig.MergeMode = true;
        iconConfig.FontDataOwnedByAtlas = false;
        iconConfig.GlyphMinAdvanceX = 14.0f;
        iconConfig.PixelSnapH = true;
        s_hasIcons = io.Fonts->AddFontFromMemoryTTF(
            s_icons.data.data(), static_cast<int>(s_icons.data.size()),
            14.0f, &iconConfig) != nullptr;
        if (!s_hasIcons)
        {
            ELOG_WARN("ImGUIFonts: icon font merge failed; UI falls back to text labels");
        }
    }

    // 树节点字体: 复制一份正文+图标字体, 图标整体下移与文字平齐
    // (Lucide 图标无降部, 嵌入文本行时视觉偏上)。
    if (body != nullptr && s_uiFont.isValid() && s_hasIcons)
    {
        ImFont* treeBody = io.Fonts->AddFontFromMemoryTTF(
            s_uiFont.data.data(), static_cast<int>(s_uiFont.data.size()),
            13.0f, &textConfig);
        if (treeBody != nullptr)
        {
            ImFontConfig treeIconConfig;
            treeIconConfig.MergeMode = true;
            treeIconConfig.FontDataOwnedByAtlas = false;
            treeIconConfig.GlyphMinAdvanceX = 14.0f;
            treeIconConfig.PixelSnapH = true;
            treeIconConfig.GlyphOffset = ImVec2(0.0f, 1.5f);
            if (io.Fonts->AddFontFromMemoryTTF(
                    s_icons.data.data(),
                    static_cast<int>(s_icons.data.size()),
                    14.0f, &treeIconConfig) != nullptr)
            {
                s_treeFont = treeBody;
            }
        }
    }

    if (s_mono.isValid())
    {
        ImFontConfig monoConfig;
        monoConfig.FontDataOwnedByAtlas = false;
        monoConfig.OversampleH = 1;
        monoConfig.OversampleV = 1;
        s_monoFont = io.Fonts->AddFontFromMemoryTTF(
            s_mono.data.data(), static_cast<int>(s_mono.data.size()),
            12.0f, &monoConfig);
    }

    io.FontDefault = body;
    ImGui::GetStyle().FontSizeBase = 13.0f;

    ELOG_INFO("ImGUIFonts: UI 13px + icons %s + mono %s",
              s_hasIcons ? "yes" : "no",
              s_monoFont != nullptr ? "yes" : "no");
    return body != nullptr;
}

bool hasIcons()
{
    return s_hasIcons;
}

ImFont* monoFont()
{
    return s_monoFont;
}

ImFont* treeFont()
{
    return s_treeFont;
}

} // namespace ImGUIFonts

} // namespace PluginUIImgui
