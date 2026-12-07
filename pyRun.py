#!/usr/bin/env python3
"""运行 Debug 版 ExeUI。"""

import subprocess
from pathlib import Path

exe = Path(__file__).resolve().parent / "build" / "bin" / "Debug" / "ExeUI.exe"
subprocess.run([str(exe)], cwd=str(exe.parent))
