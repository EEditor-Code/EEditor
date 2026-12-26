# WebAssembly 插件加载方案（方案 A：构建期静态插件注册）

> 状态：已确认采用方案 A，暂存待实现。
> 日期：2026-12-19
> 适用范围：EEditor-open 的 Emscripten / WebAssembly 构建（`ExeWeb`）

## 1. 背景与目标

桌面（Windows）版插件加载流程：

```text
ExeUI
 └─ EPluginLoader::loadPluginLibraries()
      └─ 扫描 <exeDir>/Plugin*/ → LoadLibrary/dlopen → dlsym("EPluginExportFunction")
         → 创建 EPlugin 对象 → 加入 m_pluginList
 └─ EPluginLoader::registPlugin()
      └─ 对每个插件依次：registThis → beforeInitThis → initThis → afterInitThis
           ├─ registThis(): PluginX_registNode_autogen()   ← ExeReflection 生成的元数据注册
           └─ initThis():  组装 UI 对象树 / 启动 ETimer / 注册文档委托
 └─ EManager::newDocument() → onNewDocument() 绑定树/属性模型
 └─ 主循环：ETimer 线程 → 投递到 EMainThreadPolling → 主线程 update()
```

WASM 环境的限制：

- 浏览器没有 OS 动态链接器；Emscripten `dlopen` 仅支持 `SIDE_MODULE`，且限制多（RTTI/异常/STL 跨模块、符号导出、异步 fetch 等）。
- 无进程文件系统可扫描（除非 MEMFS + `--preload-file`）。
- `EManager::instance`、`EPluginLoader::instance` 等单例必须全程序唯一。
- 插件依赖 LibCommon / ImGui / STL / RTTI，跨模块共享成本高。
- 目前 WASM 构建的 `ExeWeb` 是手工组装 UI（直接 new 面板对象），未经过 `EPluginLoader` 流程；`LibCommon/CMakeLists.txt` 在 EMSCRIPTEN 下排除了 `EPluginLoader.cpp`，`PluginUIImgui/CMakeLists.txt` 排除了 `EPluginUIImgui.cpp`。

目标：在 WASM 下跑通与桌面一致的 `EPluginLoader` 生命周期（加载 → 注册 → 初始化 → 文档绑定 → 渲染），同时保持 `ExeWeb` 打包为单个 wasm 模块，不引入 Emscripten 动态链接风险。

## 2. 总体方案

插件源码在构建期直接静态链接进 `ExeWeb` 的同一个 wasm 模块；由 CMake 生成静态插件注册表替代 `dlopen`，`EPluginLoader` 的对外接口与插件生命周期保持不变。

```text
ExeWeb main
 └─ EPluginLoader::instance()->loadPluginLibraries()   // wasm 分支：读静态注册表，创建插件对象
 └─ EPluginLoader::instance()->registPlugin()          // 原样不变：registThis → ... → afterInitThis
 └─ EManager::newDocument() + 示例对象树
 └─ emscripten_set_main_loop → EMainThreadPolling::update()
```

## 3. 详细设计

### 3.1 静态插件注册表（CMake 生成）

- 顶层 CMake 增加缓存变量 `EE_WEB_PLUGINS`（分号分隔的插件 target 列表；默认自动发现所有提供 wasm 构建的 `Plugin*`，首期包含 `PluginUIImgui`、`PluginTemplate`）。
- 为每个启用插件生成唯一工厂符号，避免多个 `EPluginExportFunction` 同名冲突：
  - wasm 构建时对插件 target 定义：
    `target_compile_definitions(PluginX PRIVATE EPluginExportFunction=PluginX_ExportFunction)`
    （插件头文件与 `.cpp` 中的声明/定义同时被宏改名，插件源码逻辑不变；桌面构建不受影响）
- 生成 `EEWebPlugins_autogen.cpp`（输出到 `<build>/ExeWeb/`）：
  ```cpp
  extern "C" EPluginPtr PluginUIImgui_ExportFunction();
  extern "C" EPluginPtr PluginTemplate_ExportFunction();

  struct WebPluginEntry { const char* name; EPluginPtr (*factory)(); };
  const WebPluginEntry g_webPlugins[] = {
      {"PluginUIImgui", &PluginUIImgui_ExportFunction},
      {"PluginTemplate", &PluginTemplate_ExportFunction},
  };
  ```
- `ExeWeb` 链接所有启用插件的静态库以及生成的注册表源文件。

### 3.2 EPluginLoader 的 wasm 分支

`LibCommon/Plugin/EPluginLoader.cpp`：

- EMSCRIPTEN 下实现 `loadPluginLibraries()`：
  - 遍历 `g_webPlugins`，调用工厂创建 `EPluginPtr`，直接加入 `m_pluginList`。
  - **不得调用现有 `loadPlugin(EPluginPtr)`**（该重载会提前调用 `registThis()`，与后续 `registPlugin()` 重复触发）；新增内部辅助或直接 push 到 `m_pluginList`。
  - 根据 `plugin->getDependencies()` 做拓扑排序（可选，保持依赖插件先初始化）。
- 不再需要 `dlopen`/`dlsym` 与目录扫描；`loadLibrary`/`loadPlugin(const char*)` 在 wasm 下可返回失败或提示不支持。
- `LibCommon/CMakeLists.txt`：去掉 EMSCRIPTEN 下对 `Plugin/EPluginLoader.cpp` 的排除（`FileInfo/EFileInfo.cpp` 仍排除，除非宿主需要）。
- `registPlugin()` 不变，仍依次调用 `registThis` / `beforeInitThis` / `initThis` / `afterInitThis`。

### 3.3 PluginUIImgui 的 web 适配

- `PluginUIImgui/CMakeLists.txt`（EMSCRIPTEN 分支）：
  - 不再排除 `EPluginUIImgui.cpp`，将其编入静态库。
  - 仍排除 `Ext/ImGUIMainWindow.cpp`（Win32/Vulkan 宿主），使用 `Ext/ImGUIMainWindowWeb.cpp`。
- `EPluginUIImgui.cpp`：
  - `initThis()` 中 `ETimer m_timer` 在 wasm 下会创建 `std::thread`（无 pthread 时抛异常），改为：
    ```cpp
    #ifdef __EMSCRIPTEN__
        m_pollingRegId = EMainThreadPolling::instance()->registDelegate(
            EBind<&EPluginUIImgui::onTimerTimeout>(this));
    #else
        m_timer.timeout = EBind<&EPluginUIImgui::onTimerTimeout>(this);
        m_timer.start(16);
    #endif
    ```
  - 析构时注销 polling delegate。
  - `registThis()` 保留 `PluginUIImgui_registNode_autogen()` 调用（依赖 3.4 生成的 autogen 头）。
  - 其它逻辑（UI 树组装、`onNewDocument` 绑定树/属性模型）不变。

### 3.4 autogen / 反射（宿主 ExeReflection）

- wasm 交叉编译时不能使用 wasm 版 `ExeReflection`，需使用**宿主编译**的 `ExeReflection`（MSVC/g++）在构建期生成：
  - `PluginX_autogen.hpp`
  - `PluginX_plugin_autogen.hpp`（提供 `PluginX_registNode_autogen()`）
  - 输出目录继续放在 `<build>/<PluginX>/`，并加入插件 include 路径。
- 集成方式（二选一，实现时确定）：
  1. CMake 缓存变量 `EE_REFLECTION_EXE` 指定宿主 ExeReflection 路径（未设置时报错并给出提示）；或
  2. wasm 构建脚本/CMake 自动用宿主工具链单独构建一份 ExeReflection 工具。
- `cmake/EEAddReflection.cmake` 增加 wasm 分支：使用宿主 ExeReflection，而非 `$<TARGET_FILE:ExeReflection>`（wasm 构建不编 ExeReflection）。
- 插件资源仍通过 `pyResource.py` 内嵌（`ee_add_resource`），wasm 下已可用。

### 3.5 ExeWeb 入口改造

- `ExeWeb/main.cpp` 改为与 `ExeUI/main.cpp` 一致：
  1. `EPluginLoader::instance()->loadPluginLibraries()`
  2. `EPluginLoader::instance()->registPlugin()`
  3. 打印已加载插件数量/名称/描述
  4. 创建文档与示例对象树（`EManager::newDocument()` 触发插件 `onNewDocument` 绑定模型）
  5. `emscripten_set_main_loop` 中调用 `EMainThreadPolling::instance()->update()`（驱动 `PluginUIImgui::onTimerTimeout` → `EUIVisitorTick` → ImGui 帧）
- 删除原 `ExeWeb` 中手工 new `EUIMainWindowImgui`/面板的代码与 `WebViewport` 的自建 UI 树（Viewport 若要保留，可改为由插件/页面注入，或后续作为独立插件项）。
- Web 日志接入（`webLogCallback` + `ImGUILogImgui`）可保留，注册时机调整到插件加载前，使插件加载日志也进入面板。

### 3.6 CMake 构建流程

- 顶层 `CMakeLists.txt` 的 `EMSCRIPTEN` 分支：

  ```cmake
  add_subdirectory(LibCommon)
  if(EE_WEB_PLUGINS)
      # 逐个 add_subdirectory(PluginX)（插件内部走 static 分支）
  endif()
  add_subdirectory(ExeWeb)
  ```

- 每个插件 CMakeLists 保持现有 EMSCRIPTEN 静态库分支；通过 `EE_WEB_PLUGINS` 控制启用。
- `ExeWeb/CMakeLists.txt` 增加生成注册表源文件的 custom command（或 configure 时写出），并把插件 target 加入链接。

## 4. 验证计划

1. **WASM 构建**：`cmake --preset wasm && cmake --build --preset wasm` 通过；生成 `build_wasm/dist/index.html/js/wasm`。
2. **插件加载日志**：浏览器控制台与 Log 面板出现：
   - `EPluginLoader` 加载插件列表（`PluginUIImgui`、`PluginTemplate`）
   - `EPluginUIImgui is registered`（autogen 注册成功）
   - `EPluginUIImgui::onNewDocument`（文档绑定成功）
3. **界面验证**：无头 Edge 截图，确认树/属性/日志/菜单/工具栏正常，属性能从 meta 读取（`PluginUIImgui_registNode_autogen` 生效）。
4. **回归**：`cmake --preset vs2022`（或 `build_vs_check`）全目标构建 + `ctest` 通过；桌面插件加载行为不变。
5. **生命周期对照**：与桌面 `ExeUI` 的插件加载日志序列对照一致。

## 5. 风险与注意点

- 插件导出函数同名：必须通过宏改名或包装层生成唯一符号。
- `loadPlugin(EPluginPtr)` 的 `registThis` 预调用：wasm 静态分支需避开，保证生命周期只走一次。
- `ETimer` 线程在 wasm 无 pthread 下不可用，必须改走 `EMainThreadPolling`。
- autogen 头文件：wasm 构建必须先生成再编插件；宿主 ExeReflection 路径/版本需固定。
- 插件依赖排序：现有 loader 未按 `getDependencies()` 排序，wasm 分支可先按注册表顺序，后续补拓扑排序。
- 静态方案不支持运行期动态安装插件（需重编译 wasm）；如后续必须支持，再另立方案 B（SIDE_MODULE `dlopen`）验证项目。

## 6. 后续可选扩展

- 方案 B 可行性 spike（`PluginTemplate` + `SIDE_MODULE` + `dlopen`）仅在需要运行期动态加载插件时启动。
- 网页端插件配置清单（JSON）控制启用哪些已编译插件。
