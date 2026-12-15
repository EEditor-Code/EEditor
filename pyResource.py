#!/usr/bin/env python3
"""扫描 Plugin*/Resource/ 下的资源文件，为每个插件生成独立的字节数组头文件。

用法:
    python pyResource.py [构建目录, 默认 build]
    python pyResource.py build --plugin PluginTemplate
输出: <构建目录>/PluginXXX/PluginXXXResource_autogen.h

数组命名规则: plugin_<插件名去掉Plugin前缀>_<文件名>_<扩展名>
   如 PluginJson/Resource/iconDocument.svg
   -> plugin_json_icon_document_svg
   并生成 format 宏: #define plugin_..._svg_format "svg"
"""

import argparse
import os
import re
import sys

SOURCE_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_BUILD_DIR = "build"  # 可用命令行参数覆盖(多构建目录: build / build/compdb / ...)
RESOURCE_DIR_NAME = "Resource"  # 插件资源目录名(首字母大写)
PLUGIN_PATTERN = re.compile(r'^Plugin\w+$', re.ASCII)


def to_identifier(value):
    """非字母数字字符转下划线, 连续下划线合并, 返回合法 C 标识符片段"""
    value = re.sub(r'[^0-9a-zA-Z]', '_', value)
    value = re.sub(r'_+', '_', value).strip('_')
    return value


def escape_c_string(value):
    """转义写入 C 字符串字面量的文件名/扩展名"""
    return value.replace('\\', '\\\\').replace('"', '\\"')


def collect_plugins(plugin_filter):
    """返回 [(插件目录名, 资源目录绝对路径), ...]; --plugin 未命中时退出码 2"""
    if plugin_filter:
        plugins = []
        for name in sorted(set(plugin_filter)):
            res_dir = os.path.join(SOURCE_DIR, name, RESOURCE_DIR_NAME)
            if not PLUGIN_PATTERN.match(name) or not os.path.isdir(res_dir):
                print("pyResource: plugin '%s' not found or has no %s/ directory"
                      % (name, RESOURCE_DIR_NAME), file=sys.stderr)
                raise SystemExit(2)
            plugins.append((name, res_dir))
        return plugins

    plugins = []
    for entry in sorted(os.listdir(SOURCE_DIR)):
        if not PLUGIN_PATTERN.match(entry):
            continue
        res_dir = os.path.join(SOURCE_DIR, entry, RESOURCE_DIR_NAME)
        if os.path.isdir(res_dir):
            plugins.append((entry, res_dir))
    return plugins


def generate_plugin_header(plugin_name, res_dir):
    """生成单个插件的资源头文件内容(数组 + format 宏 + 统一入口函数)"""
    plugin_slug = to_identifier(plugin_name[len("Plugin"):].lower())
    lines = []
    lines.append("// %sResource_autogen.h - 自动生成,请勿手改" % plugin_name)
    lines.append("// 重新生成: python pyResource.py")
    lines.append("// 数据源: %s/%s/ 下的所有文件" % (plugin_name, RESOURCE_DIR_NAME))
    lines.append("#ifndef %s_RESOURCE_AUTOGEN_H" % plugin_name.upper())
    lines.append("#define %s_RESOURCE_AUTOGEN_H" % plugin_name.upper())
    lines.append("")
    lines.append("#include <Resource/EResource.h>")
    lines.append("#include <cstring>")
    lines.append("")

    total_bytes = 0
    entries = []      # (文件名, 数组名) 供入口函数使用
    used_arrays = {}  # 数组名 -> 文件名, 用于归一化后的重名检测

    for fname in sorted(os.listdir(res_dir)):
        fpath = os.path.join(res_dir, fname)
        if not os.path.isfile(fpath):
            continue
        if os.path.getsize(fpath) == 0:
            print("pyResource: skip empty resource %s/%s" % (plugin_name, fname), file=sys.stderr)
            continue

        name, dot_ext = os.path.splitext(fname)
        ext = dot_ext.lstrip('.').lower()
        arr_name = "plugin_%s_%s_%s" % (
            plugin_slug, to_identifier(name.lower()), to_identifier(ext) or "bin")
        if arr_name in used_arrays:
            print("pyResource: identifier collision in %s: '%s' and '%s' -> %s"
                  % (plugin_name, used_arrays[arr_name], fname, arr_name), file=sys.stderr)
            raise SystemExit(3)
        used_arrays[arr_name] = fname
        entries.append((fname, arr_name))

        with open(fpath, 'rb') as f:
            data = f.read()
        total_bytes += len(data)

        lines.append("// --- %s ---" % fname)
        lines.append('#define %s_format "%s"' % (arr_name, escape_c_string(ext)))
        lines.append("static const unsigned char %s[] = {" % arr_name)
        for i in range(0, len(data), 16):
            chunk = data[i:i + 16]
            lines.append("    " + ", ".join("0x%02X" % b for b in chunk) + ",")
        lines.append("};")
        lines.append("")

    lines.append("/**根据资源文件名(如 \"xxx.png\")返回对应的 EResource;")
    lines.append(" * 找不到时返回无效资源(isValid() == false)*/")
    lines.append("static inline EResource %s_getResource(const char* fileName)" % plugin_name)
    lines.append("{")
    for fname, arr_name in entries:
        lines.append("    if (std::strcmp(fileName, \"%s\") == 0)" % escape_c_string(fname))
        lines.append("    {")
        lines.append("        return EResource::fromMemory(")
        lines.append("            %s," % arr_name)
        lines.append("            sizeof(%s)," % arr_name)
        lines.append("            %s_format);" % arr_name)
        lines.append("    }")
    lines.append("    return EResource();")
    lines.append("}")
    lines.append("")
    lines.append("#endif // %s_RESOURCE_AUTOGEN_H" % plugin_name.upper())
    return "\n".join(lines), total_bytes


def write_if_changed(out_file, content):
    """内容未变化时不写(保住 mtime); 变化时经临时文件原子替换"""
    try:
        with open(out_file, 'r', encoding='utf-8') as f:
            if f.read() == content:
                return False
    except OSError:
        pass

    os.makedirs(os.path.dirname(out_file), exist_ok=True)
    tmp_file = out_file + ".tmp"
    with open(tmp_file, 'w', encoding='utf-8', newline='\n') as f:
        f.write(content)
    os.replace(tmp_file, out_file)
    return True


def main():
    parser = argparse.ArgumentParser(
        description="Generate embedded resource headers for EEditor-open plugins")
    parser.add_argument("build_dir", nargs="?", default=DEFAULT_BUILD_DIR,
                        help="构建目录(默认 build, 相对路径按脚本目录解析)")
    parser.add_argument("--plugin", action="append", default=None,
                        help="只生成指定插件的资源(可重复)")
    args = parser.parse_args()

    build_dir = args.build_dir
    if not os.path.isabs(build_dir):
        build_dir = os.path.join(SOURCE_DIR, build_dir)

    plugins = collect_plugins(args.plugin)
    if not plugins:
        print("No plugins with %s/ directory found" % RESOURCE_DIR_NAME)
        return 0

    for plugin_name, res_dir in plugins:
        header, total_bytes = generate_plugin_header(plugin_name, res_dir)
        out_file = os.path.join(build_dir, plugin_name, "%sResource_autogen.h" % plugin_name)
        if write_if_changed(out_file, header):
            print("Generated: %s (%d bytes)" % (out_file, total_bytes))

    return 0


if __name__ == "__main__":
    sys.exit(main())
