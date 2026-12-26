# ENodeRef 与 EITEMPTR：E...Ptr 引用属性的序列化方案

## 一、现状回顾

- 反射（`AutogenCodeGenerator`）把所有 `E...Ptr` 成员统一映射为 `typeName = "intptr_t"`、`ifNodeRef = true`、`refClassName = 去掉 Ptr 的类名`，并生成 `_ptr` 版 `OnSet/OnGet`（经 `EVariant::to_intptr_t()` 在智能指针与 `intptr_t` 之间互转）。
- `EVariant` 用枚举 `INTPTR_T` 存裸指针；`ENodeMeta::ENodeMeta_typeStrArray` 对应 `"intptr_t"`。
- 当前 `serialToData` 直接跳过 `typeName == "intptr_t"` 的属性；`unserialFromData` 也跳过。

## 二、两种 E...Ptr 属性的区分

| | 情况 A：普通对象引用 | 情况 B：类内自建 UI 控件指针 |
|---|---|---|
| 例子 | `ENodePtr ui_testRefNode`、`ENodeDemoPtr ui_testDemoPtr`、`ESensorPtr ui_angleSensor` | `EUIPolarPlotPtr ui_polarPlot`（`EScopePolarPlot`） |
| 目标类 | 普通 `ENode` 派生（`ENode`/`ENodeDemo`/`ESensor`） | 派生自 `EUIBase`（`EUIPolarPlot : EUIBase`） |
| 语义 | 引用模型树里的某个 item，用户在属性面板选择 | 所属类在构造函数里经工厂自建，属性面板只是把真实控件嵌进来显示；不是用户可配置的关联 |
| 序列化 | 存目标 item 的 **id**；反序列化按 id 找回对象 | **不存、不恢复**（保留构造时自建的实例） |

**判据**：反射时看 `E...Ptr` 去掉 `Ptr` 后的目标类在类层次上是否派生自 `EUIBase`。反射的 indexRoots 含 `LibCommon`（可解析 `UI/EUIBase.h` 及其派生类），沿 `parentNameList` 递归判定即可。

## 三、LibCommon 新增 `ENodeRef`

新增 `LibCommon/Item/ENodeRef.h/.cpp`：

```cpp
/**对某个 ENode 的引用: id + (解析后的)目标指针。非拥有; 序列化只落 id。*/
class COMMON_DLL ENodeRef
{
public:
    ENodeRef();                    // 空引用 (id=0, item=nullptr)
    explicit ENodeRef(int id);     // 仅 id(反序列化的未解析态)
    explicit ENodeRef(ENode* item);// 由对象取 id + 缓存指针
    int getId() const;
    ENode* getNode() const;        // 未解析时 nullptr
    bool isResolved() const;       // m_node != nullptr
    bool resolve(ENode* item);     // 反序列化后按 id 回填(校验 id 相符), 成功返回 true
    void reset();
    ...
private:
    int m_id = 0;
    ENode* m_node = nullptr;       // 非拥有弱指针
};
```

角色：在「属性通道 / 序列化数据」中承载「按 id 表示的引用」，并在反序列化时先以未解析态存在、idMap 建好后 `resolve` 回填。

## 四、EVariant 改造

1. **`INTPTR_T` → `EITEMPTR` 改名**（语义不变，仍是裸指针，沿用现有 intptr_t 存取逻辑）：
   - `EVariant.h` 枚举项改名（保持枚举位置不变）；
   - `ENodeMeta.cpp` 类型表 `"intptr_t"` → `"EITEMPTR"`；
   - `EVariant(intptr_t)` / `operator=(intptr_t)` / `to_intptr_t()` 等 C++ 存取 API 建议**保留原名**，只改类型标签/枚举名，避免大范围改动（也可加 `to_ENodePtr()` 别名）；
   - 同步所有引用点：`ESerializeDataWriter/Reader`（`writeVariant/readVariant` 里的 `INTPTR_T`）、`PluginUIImgui/Ext/ImGUIProperty.cpp`（`typeName == "intptr_t"` 与 `EVariant::INTPTR_T`）、`ExeReflection` 的白名单/模板/注释、tests。
2. **新增变体种类 `NODE_REF`（typeName `"ENodeRef"`）**：
   - 枚举**追加在 `BOOL_LIST` 之后**（不打乱既有枚举序号 → 二进制 type 字节兼容）；
   - `value_ptr` 存堆上的 `ENodeRef*`（与 STRING/列表等复杂类型同款），`clear()` 补释放分支；
   - 增补 `EVariant(const ENodeRef&)`、`operator=(const ENodeRef&)`、`to_ENodeRef()`；`getStrForDebug/getStrForDisplay` 补展示；
   - `ENodeMeta_typeStrArray` 末尾追加 `"ENodeRef"` 并更新 `static_assert`。

## 五、Writer / Reader 对 ENodeRef 的支持

- `ESerializeDataWriter::writeVariant`：`case NODE_REF` → 写 `int`（`ref.getId()`）；不落指针。
- `ESerializeDataReader::readVariant`：`case NODE_REF` → 读 `int id` → `v = ENodeRef(id)`（未解析态）。

## 六、反射流程改造（ExeReflection / ENodeMetaProperty）

1. **改名**：`isEVariantSupportedType` 的白名单、3 处 `isEPtrType` 守卫（收集/属性生成/`replaceMemberVarBlock`）、模板里 E...Ptr 成员的 `typeName` 生成，全部 `intptr_t` → `EITEMPTR`；生成的 `OnSet_ptr/OnGet_ptr` 仍然走 `to_intptr_t()` 指针逻辑（按"还是按目前 intptr_t 的逻辑"）。字面 `intptr_t` 成员（如 `m_attached`）也映射到 `EITEMPTR`。
2. **标记两种情况**：`ENodeMetaProperty` 新增字段（建议 `bool ifNodeRefInternal = false;` 或类似命名）：
   - 生成 E...Ptr 属性时仍设 `ifNodeRef = true`、`refClassName = X`；
   - 若 `X` 的类层次派生自 `EUIBase` → 置 `ifNodeRefInternal = true`（情况 B）；
   - autogen 模板增加 `#PROP_IF_ITEM_REF_INTERNAL#` 占位替换；
   - 该标志供序列化跳过（情况 B 不存不恢复），后续属性面板也可用它决定"嵌入控件" vs "对象选择器"。
3. 属性面板（`ImGUIProperty`）本阶段只需同步改名；情况 B 的控件嵌入可另行处理。

## 七、ESerializer 改造

### serialToData（属性写循环）

对每个属性：
- `typeName == "EITEMPTR"` 且 `ifNodeRef && !ifNodeRefInternal`（情况 A）：
  - `prop->getPropertyValue(val)` 取到指针（`EVariant` 是 `EITEMPTR`）→ `ENode* target` → 构造 `ENodeRef(target)`（空指针则 id=0）→ `writer.writeVariant(EVariant(ENodeRef))`，数据里就是一个 `NODE_REF` 标签 + int id；
- 其他 `EITEMPTR` 属性（情况 B 自建 UI 指针、`ifNodeRef=false` 的普通指针）：**跳过**（沿用现在 intptr_t 跳过逻辑）；
- 其他类型属性不变。`serializableCount` 的统计与写属性循环共用同一套跳过判定。

### unserialFromData

1. 读属性时遇到 `EITEMPTR` 属性：流里的值应是 `NODE_REF`（`ENodeRef`，未解析 id）。
   - id <= 0 → 直接按空指针写入（或跳过）；
   - id > 0 → 目标节点可能尚未创建（节点表是边读边建的）→ **记入 pending 列表** `{ prop, refId }`，暂时不写属性。
2. 节点表 + 边表全部重建完后，遍历 pending：
   - `idMap.find(refId)` 找到 → 构造指针型 `EVariant`（`EITEMPTR`，值 = `ENode*`）→ `prop->setPropertyValue(val)`，由既有生成的 `OnSet_ptr`（`to_intptr_t()`）写回 `E...Ptr` 成员；
   - 找不到（悬垂引用/树外目标）→ `ELOG_WARN`，属性保持空。
3. 情况 B 的属性序列化时没写，读端自然不会碰它 → 保留构造函数自建的实例（这正是特例需要的效果）。

## 八、改动文件清单

- 新增：`LibCommon/Item/ENodeRef.h/.cpp`
- 修改：`LibCommon/Variant/EVariant.h/.cpp`、`LibCommon/Item/ENodeMeta.cpp`、`LibCommon/Item/ENodeMetaProperty.h`
- 修改：`LibCommon/Serializer/ESerializeDataWriter.cpp`、`ESerializeDataReader.cpp`、`ESerializer.cpp`
- 修改：`ExeReflection/AutogenCodeGenerator.cpp`（改名 + EUIBase 判定 + 新占位符）
- 修改：`PluginUIImgui/Ext/ImGUIProperty.cpp`（改名同步）
- 修改：`tests/`（既有引用改名；新增 ESerializer 往返测试：引用属性 id 还原、悬垂引用、情况 B 不被改写等）
- 注释同步：`PluginTemplate/Nodes/ENodeDemo.h`、相关 readme

## 九、需要确认的点

1. 情况 B 判据用「目标类派生自 `EUIBase`」是否可以？有没有其他自建指针类不属于 `EUIBase`？
2. `ENodeMetaProperty` 新标志命名（暂拟 `ifNodeRefInternal`），是否接受新增字段？
3. 回写路径：倾向 ESerializer 解析 id→指针后走既有的 `EITEMPTR`/`OnSet_ptr` 通道（反射模板除了改名基本不动）；如果希望生成的 `OnSet/OnGet` 直接支持 `ENodeRef` 变体（`value.to_ENodeRef()`），改动会更大。
4. `EVariant` 里 `EVariant(intptr_t)`/`to_intptr_t()` 这些 C++ 函数名是否保持不动（只改枚举名与 typeName 字符串）？
