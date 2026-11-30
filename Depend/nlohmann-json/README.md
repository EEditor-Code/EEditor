# nlohmann/json

- 版本：v3.11.3
- 仓库：https://github.com/nlohmann/json
- 下载：https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.11.3
- 单头文件：`nlohmann/json.hpp`
- 许可：MIT（见 `LICENSE.MIT`）

## 文件说明

```text
Depend/nlohmann-json/
├─ nlohmann/json.hpp   # 单头文件库
├─ LICENSE.MIT         # MIT 许可
├─ VERSION.txt         # 版本与来源
└─ README.md
```

## 使用方式

CMake 中已定义：

```cmake
NLOHMANN_JSON_INCLUDE_DIR = ${DEPEND_DIR}/nlohmann-json
```

代码中直接：

```cpp
#include <nlohmann/json.hpp>
```

## 更新方式

1. 下载新版本 tar.gz；
2. 用其中的 `single_include/nlohmann/json.hpp` 替换本目录的 `nlohmann/json.hpp`；
3. 同步更新 `LICENSE.MIT`、`VERSION.txt` 与 README 中的版本号；
4. 校验 sha256 后重新构建。

## 当前校验值

```text
json.hpp sha256: 9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6
```
