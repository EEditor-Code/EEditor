// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "ImGUIFonts.h"

#include <ECommonDefines.h>
#include <PluginUIImguiResource_autogen.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace PluginUIImgui
{

namespace ImGUIFonts
{

namespace
{

bool s_loaded = false;
bool s_hasIcons = false;
bool s_hasCjk = false;
ImFont* s_monoFont = nullptr;
ImFont* s_treeFont = nullptr;

#if defined(_WIN32)
/**系统 CJK 字体回退数据(ImGui 1.92 要求字体源数据在 atlas 存活期一直有效, 故静态持有)。
 *  内嵌的 uiFont(Roboto)/uiMono(JetBrains Mono)/uiIcons(lucide) 都不含中文字形,
 *  中文输入会画成缺失字形(乱码)。这里在运行时读一份 Windows 自带中文字体并入各字体;
 *  不随包分发字体文件, 且 1.92 动态图集只光栅化实际用到的字形。*/
std::vector<char>& cjkFontData()
{
    static std::vector<char> data;
    return data;
}

bool loadSystemCjkFontData()
{
    std::vector<char>& data = cjkFontData();
    if (!data.empty())
    {
        return true;
    }

    const char* systemRoot = std::getenv("SystemRoot");
    if (systemRoot == nullptr || systemRoot[0] == '\0')
    {
        systemRoot = std::getenv("WINDIR");
    }
    if (systemRoot == nullptr || systemRoot[0] == '\0')
    {
        return false;
    }

    // 优先 Microsoft YaHei(ttc 第 0 个字体), 退化到 SimHei / DengXian / SimSun。
    static const char* kCandidates[] = {
        "msyh.ttc", "simhei.ttf", "Deng.ttf", "simsun.ttc"};
    for (const char* candidate : kCandidates)
    {
        char path[1024] = {};
        std::snprintf(path, sizeof(path), "%s\\Fonts\\%s", systemRoot, candidate);
        FILE* file = std::fopen(path, "rb");
        if (file == nullptr)
        {
            continue;
        }
        std::fseek(file, 0, SEEK_END);
        const long size = std::ftell(file);
        std::fseek(file, 0, SEEK_SET);
        if (size <= 0 || size > (32 << 20))
        {
            std::fclose(file);
            continue;
        }
        data.resize(static_cast<size_t>(size));
        const size_t read = std::fread(data.data(), 1, data.size(), file);
        std::fclose(file);
        if (read == data.size())
        {
            ELOG_INFO("ImGUIFonts: CJK fallback font = %s (%ld bytes)", candidate, size);
            return true;
        }
        data.clear();
    }
    return false;
}

/**把系统 CJK 字体以 MergeMode 并入当前字体(即最近一次非合并 AddFont* 创建的字体)。*/
bool addCjkMerge(float sizePx)
{
    if (!loadSystemCjkFontData())
    {
        return false;
    }
    ImFontConfig cjkConfig;
    cjkConfig.MergeMode = true;
    cjkConfig.FontDataOwnedByAtlas = false;
    cjkConfig.FontNo = 0;
    return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(
               cjkFontData().data(), static_cast<int>(cjkFontData().size()),
               sizePx, &cjkConfig) != nullptr;
}
#else
bool addCjkMerge(float)
{
    return false; // Web/Emscripten 读不到系统字体目录; 需要时再往 Resource 里内嵌子集字体。
}
#endif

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

    // 中文回退(正文字体): Roboto 无 CJK 字形，并入系统中文系统字体；中文输入才有字形可画。
    if (body != nullptr)
    {
        s_hasCjk = addCjkMerge(13.0f);
        if (!s_hasCjk)
        {
            ELOG_WARN("ImGUIFonts: no system CJK font found; Chinese text renders as missing glyphs");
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
            // 树内联重命名等场景的中文输入同样需要 CJK 字形。
            addCjkMerge(13.0f);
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
        if (s_monoFont != nullptr)
        {
            // 日志面板里含中文日志(ELOG 文案), 等宽字体同样并入 CJK 回退。
            addCjkMerge(12.0f);
        }
    }

    io.FontDefault = body;
    ImGui::GetStyle().FontSizeBase = 13.0f;

    ELOG_INFO("ImGUIFonts: UI 13px + icons %s + mono %s + cjk %s",
              s_hasIcons ? "yes" : "no",
              s_monoFont != nullptr ? "yes" : "no",
              s_hasCjk ? "yes" : "no");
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
