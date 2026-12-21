#!/usr/bin/env python3
"""Prepare embedded UI font/icon assets for PluginUIImgui.

Downloads (development-time only):
  * Roboto Regular (Apache-2.0) via Google Fonts static TTF
  * JetBrains Mono Regular (OFL-1.1) via Google Fonts static TTF
  * Lucide 1.91.0 icon font (ISC) via unpkg

Then subsets Lucide to the glyphs used by the UI, writes the three TTFs into
PluginUIImgui/Resource/ and generates PluginUIImgui/Ext/ImGUIIcons.h with the
UTF-8 code points of the kept glyphs.

Fallbacks when downloads fail:
  * UI text : Dear ImGui misc/fonts/DroidSans.ttf
  * Mono    : Dear ImGui misc/fonts/Cousine-Regular.ttf

Usage: python tools/prepare_ui_assets.py
"""

import io
import re
import sys
import urllib.request
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
RES_DIR = ROOT / "PluginUIImgui" / "Resource"
EXT_DIR = ROOT / "PluginUIImgui" / "Ext"
IMGUI_FONTS = ROOT / "Depend" / "imgui" / "imgui-1.93.1-docking" / "misc" / "fonts"

LUCIDE_URL = "https://unpkg.com/lucide-static@1.91.0/font/lucide.ttf"
GOOGLE_CSS = "https://fonts.googleapis.com/css?family={}"

# (enum name, Lucide glyph name)
ICONS = [
    ("Add", "plus"),
    ("Delete", "trash-2"),
    ("DeleteSubTree", "trash-2"),
    ("ChangeParent", "merge"),
    ("Copy", "copy"),
    ("CopySubTree", "copy-plus"),
    ("UnfoldAll", "chevrons-down"),
    ("Search", "search"),
    ("Close", "x"),
    ("Filter", "filter"),
    ("New", "file-plus"),
    ("Open", "folder-open"),
    ("Save", "save"),
    ("Select", "mouse-pointer-2"),
    ("Move", "move"),
    ("Rotate", "rotate-cw"),
    ("Reset", "rotate-ccw"),
    ("AutoScroll", "arrow-down-to-line"),
    ("ChevronRight", "chevron-right"),
    ("ChevronDown", "chevron-down"),
    ("Eye", "eye"),
    ("Lock", "lock"),
    ("Folder", "folder"),
    ("Box", "box"),
    ("Circle", "circle"),
    ("Cylinder", "cylinder"),
    ("Camera", "camera"),
    ("Lightbulb", "lightbulb"),
    ("Settings", "settings"),
    ("Ellipsis", "ellipsis"),
    ("Rename", "pencil"),
    ("Undo", "undo-2"),
    ("Redo", "redo-2"),
    ("Help", "circle-help"),
    ("Info", "info"),
    # 属性面板类型图标
    ("TypeInt", "numbers"),
    ("TypeDouble", "chart-spline"),
    ("TypeBool", "toggle-left"),
    ("TypeString", "type"),
    ("TypeVec2", "move"),
    ("TypeVec3", "move-3-d"),
    ("TypeVec4", "axis-3-d"),
    ("TypeColor", "palette"),
    ("TypeMatrix", "grid-3-x-3"),
    ("TypeEnum", "list-filter"),
    ("TypeIntList", "list"),
    ("TypeDoubleList", "list-ordered"),
    ("TypeStringList", "list"),
    ("TypeBoolList", "list-checks"),
    ("TypeVariant", "braces"),
    ("TypeRef", "link"),
    ("TypeFunction", "function-square"),
    # Windows 菜单图标
    ("MenuTree", "folder-tree"),
    ("MenuProperty", "sliders-horizontal"),
    ("MenuLog", "scroll-text"),
]


def fetch(url, headers=None, timeout=30):
    request = urllib.request.Request(url, headers=headers or {})
    with urllib.request.urlopen(request, timeout=timeout) as response:
        return response.read()


def fetch_google_font(family):
    css = fetch(GOOGLE_CSS.format(family), {"User-Agent": "Mozilla/4.0"}).decode("utf-8")
    match = re.search(r"url\((https://[^)]+\.ttf)\)", css)
    if not match:
        raise RuntimeError("no TTF url in Google Fonts CSS for %s" % family)
    return fetch(match.group(1))


def utf8_literal(codepoint):
    if codepoint <= 0xFFFF:
        return 'u8"\\u%04X"' % codepoint
    return 'u8"\\U%08X"' % codepoint


def main():
    RES_DIR.mkdir(parents=True, exist_ok=True)
    EXT_DIR.mkdir(parents=True, exist_ok=True)

    # UI text font
    try:
        ui_font = fetch_google_font("Roboto:400")
        print("downloaded Roboto Regular (%d bytes)" % len(ui_font))
    except Exception as error:
        print("Roboto download failed (%s), fallback DroidSans" % error)
        ui_font = (IMGUI_FONTS / "DroidSans.ttf").read_bytes()

    # Monospace font
    try:
        mono_font = fetch_google_font("JetBrains+Mono:400")
        print("downloaded JetBrains Mono (%d bytes)" % len(mono_font))
    except Exception as error:
        print("JetBrains Mono download failed (%s), fallback Cousine" % error)
        mono_font = (IMGUI_FONTS / "Cousine-Regular.ttf").read_bytes()

    # Lucide icon font + subset
    lucide_data = fetch(LUCIDE_URL)
    print("downloaded Lucide (%d bytes)" % len(lucide_data))
    font = TTFont(io.BytesIO(lucide_data))
    # 图标字体不需要 OpenType 布局表；Lucide 1.91 的 GSUB 与 fontTools 子集器
    # 不兼容，直接丢弃（跳过反序列化）。
    for tag in ("GSUB", "GPOS", "GDEF", "MATH", "morx", "kerx", "BASE"):
        if tag in font.reader.tables:
            del font[tag]
    cmap = font.getBestCmap()
    name_to_cp = {}
    for codepoint, name in cmap.items():
        if name not in name_to_cp or codepoint < name_to_cp[name]:
            name_to_cp[name] = codepoint

    missing = [name for _, name in ICONS if name not in name_to_cp]
    if missing:
        print("Lucide glyphs missing: %s" % ", ".join(missing), file=sys.stderr)
        print("Available sample: %s" % ", ".join(sorted(name_to_cp)[:40]), file=sys.stderr)
        return 2

    options = subset.Options()
    options.glyph_names = True
    options.notdef_outline = True
    options.name_IDs = ["*"]
    options.name_legacy = True
    options.name_languages = ["*"]
    options.layout_features = []
    subsetter = subset.Subsetter(options)
    subsetter.populate(unicodes=[name_to_cp[name] for _, name in ICONS])
    subsetter.subset(font)

    icon_buffer = io.BytesIO()
    font.save(icon_buffer)
    icon_data = icon_buffer.getvalue()
    print("subset Lucide: %d -> %d bytes" % (len(lucide_data), len(icon_data)))

    (RES_DIR / "uiFont.ttf").write_bytes(ui_font)
    (RES_DIR / "uiMono.ttf").write_bytes(mono_font)
    (RES_DIR / "uiIcons.ttf").write_bytes(icon_data)
    print("wrote %s/uiFont.ttf, uiMono.ttf, uiIcons.ttf" % RES_DIR)

    lines = []
    lines.append("// SPDX-License-Identifier: LGPL-2.1-or-later")
    lines.append("// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>")
    lines.append("// Generated by tools/prepare_ui_assets.py from Lucide 1.91.0 (ISC).")
    lines.append("// Do not edit by hand.")
    lines.append("")
    lines.append("#ifndef H_PLUGIN_UI_IMGUI_ICONS")
    lines.append("#define H_PLUGIN_UI_IMGUI_ICONS")
    lines.append("")
    lines.append("namespace PluginUIImgui")
    lines.append("{")
    lines.append("")
    lines.append("enum class UiIcon")
    lines.append("{")
    for enum_name, _ in ICONS:
        lines.append("    %s," % enum_name)
    lines.append("};")
    lines.append("")
    lines.append("inline const char* uiIcon(UiIcon icon)")
    lines.append("{")
    lines.append("    switch (icon)")
    lines.append("    {")
    for enum_name, glyph_name in ICONS:
        lines.append("    case UiIcon::%s: return %s; // %s"
                     % (enum_name, utf8_literal(name_to_cp[glyph_name]), glyph_name))
    lines.append("    }")
    lines.append('    return "";')
    lines.append("}")
    lines.append("")
    lines.append("} // namespace PluginUIImgui")
    lines.append("")
    lines.append("#endif // H_PLUGIN_UI_IMGUI_ICONS")
    (EXT_DIR / "ImGUIIcons.h").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("wrote %s/ImGUIIcons.h" % EXT_DIR)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
