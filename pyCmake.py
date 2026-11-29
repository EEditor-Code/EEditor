#!/usr/bin/env python3
"""pyCmake.py — EEditor-open 统一构建

管理唯一的 build 目录：配置（configure）与编译（build），可选安装（install）。
参考 EEditor2/source/pyCmakeManager.py，按本仓库（根目录即 CMake 源目录）简化。

用法:
    python pyCmake.py
    python pyCmake.py configure
    python pyCmake.py build --config Release
    python pyCmake.py build --cmake-target LibCommon
    python pyCmake.py install
"""

import argparse
import os
import subprocess
import sys
from pathlib import Path

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

SOURCE_DIR = Path(__file__).resolve().parent
DEFAULT_BUILD_DIR = SOURCE_DIR / "build"
DEFAULT_INSTALL_DIR = SOURCE_DIR / "install"
DEFAULT_CONFIG = "Debug"


def run(cmd, cwd=None):
    print("执行:", " ".join(str(c) for c in cmd))
    try:
        return subprocess.call([str(c) for c in cmd], cwd=cwd) == 0
    except FileNotFoundError:
        print(f"找不到命令: {cmd[0]}")
        return False


def resolve_dir(value):
    path = Path(value)
    if not path.is_absolute():
        path = SOURCE_DIR / path
    return path.resolve()


def detect_generator(build_dir):
    """优先沿用 build 目录缓存，否则检测 Visual Studio。"""
    cache = os.path.join(build_dir, "CMakeCache.txt")
    if os.path.exists(cache):
        generator = None
        arch = None
        with open(cache, encoding="utf-8", errors="ignore") as f:
            for line in f:
                if line.startswith("CMAKE_GENERATOR:INTERNAL="):
                    generator = line.strip().split("=", 1)[1]
                elif line.startswith("CMAKE_GENERATOR_PLATFORM:INTERNAL="):
                    arch = line.strip().split("=", 1)[1]
        if generator:
            return generator, arch

    vswhere = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    if os.path.exists(vswhere):
        try:
            result = subprocess.run(
                [vswhere, "-latest", "-products", "*",
                 "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                 "-property", "catalog_productLineVersion"],
                capture_output=True, text=True, timeout=30)
            year = result.stdout.strip()
            major = {"2019": "16", "2022": "17", "2025": "18"}.get(year)
            if major:
                return f"Visual Studio {major} {year}", "x64"
        except Exception:
            pass

    return "Visual Studio 17 2022", "x64"


def configure(args):
    build_dir = resolve_dir(args.build_dir)
    build_dir.mkdir(parents=True, exist_ok=True)
    generator, arch = detect_generator(str(build_dir))
    cmd = ["cmake", "-S", str(SOURCE_DIR), "-B", str(build_dir), "-G", generator]
    if arch:
        cmd += ["-A", arch]
    if not run(cmd):
        print("配置失败!")
        return False
    print("配置成功完成!")
    return True


def build(args):
    build_dir = resolve_dir(args.build_dir)
    cache = build_dir / "CMakeCache.txt"
    if not cache.exists():
        print(f"未找到 {cache}，请先运行 configure。")
        return False

    cmd = ["cmake", "--build", str(build_dir),
           "--config", args.config, "--parallel"]
    if args.jobs:
        cmd += [str(args.jobs)]
    if args.cmake_target:
        cmd += ["--target", args.cmake_target]
    if not run(cmd):
        print("构建失败!")
        return False
    print("构建成功完成!")
    return True


def install(args):
    build_dir = resolve_dir(args.build_dir)
    cache = build_dir / "CMakeCache.txt"
    if not cache.exists():
        print(f"未找到 {cache}，请先运行 configure 和 build。")
        return False

    install_dir = resolve_dir(args.install_prefix)
    cmd = ["cmake", "--install", str(build_dir),
           "--config", args.config, "--prefix", str(install_dir)]
    if not run(cmd):
        print("安装失败!")
        return False
    print("安装成功完成!")
    return True


def main():
    parser = argparse.ArgumentParser(
        description="EEditor-open 统一构建（LibCommon + tests）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
示例:
  python pyCmake.py
  python pyCmake.py configure
  python pyCmake.py build --config Release
  python pyCmake.py build --cmake-target LibCommon
  python pyCmake.py install
""")
    parser.add_argument("action", nargs="?", default="all",
                        choices=["all", "configure", "build", "install"],
                        help="动作: all(默认)=configure+build, configure, build, install")
    parser.add_argument("--config", default=DEFAULT_CONFIG,
                        choices=["Debug", "Release", "RelWithDebInfo", "MinSizeRel"],
                        help=f"构建配置 (默认: {DEFAULT_CONFIG})")
    parser.add_argument("--build-dir", default=str(DEFAULT_BUILD_DIR),
                        help=f"构建目录 (默认: {DEFAULT_BUILD_DIR})")
    parser.add_argument("--install-prefix", default=str(DEFAULT_INSTALL_DIR),
                        help=f"安装目录 (默认: {DEFAULT_INSTALL_DIR})")
    parser.add_argument("--cmake-target", default=None,
                        help="仅构建指定 CMake target（默认构建全部）")
    parser.add_argument("--jobs", type=int, default=None,
                        help="并行任务数（默认使用 cmake --parallel 自动值）")

    args = parser.parse_args()

    ok = True
    if args.action in ("all", "configure"):
        ok = configure(args)
    if ok and args.action in ("all", "build"):
        ok = build(args)
    if ok and args.action == "install":
        ok = install(args)

    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
