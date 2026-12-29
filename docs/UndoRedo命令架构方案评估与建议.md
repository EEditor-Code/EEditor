# Undo/Redo 命令架构：评估与建议

## 结论

你的思路可行，而且比 EEditor2 现有的命令实现更适合当前的 EEditor-open 项目。我建议采用「**每种操作一个 ECommand 子类，子类自己持有数据并实现 undo/redo，ECommandManager 只负责栈管理和调用**」的做法，但需要先定清楚几条边界：执行入口、数据层与 UI 层的分离、属性编辑合并、文档切换清历史、节点生命周期。

## 对 EEditor2 现有实现的评估

EEditor2 当前的做法问题确实明显：

- `ECommand` 本身只是个继承 `ENode` 的空壳，真正的 undo/redo 逻辑散落在 `EItemModel::delUndoXxx`、`EUITree::delUndoXxx` 里，通过 `EBind` 注册委托；读一个操作要跨三四个类。
- 命令参数通过 `cmd->getOrCreatMeta()->addProperty("_oldParentIds", EVariant(...))` 这种弱类型元数据传递，还要手工修正 `typeName`，容易出错。
- 删除/移动依赖 `ESerializer` 快照 + 反序列化恢复，undo 回来是新对象（需要按 id 还原），丢失原对象指针，逻辑还特别绕。
- 浅删/深删/移动这些操作需要记录父 id、子索引、子 id、展开状态等大量并列的列表，数据结构和恢复代码都很冗长。

你的子类方案的优势正好对应这些痛点：

- **内聚**：一个操作的状态、undo、redo 都在同一个类里；新增操作只需加一个类文件。
- **类型安全**：状态用强类型成员（`ENodePtr`、`int`、`EVariant`、`EVector<...>`），不再使用 `_oldParentIds` 风格。
- **对象身份保持**：`ENode` 是 `ESmartPtr` 管理，删除节点时子类持有被删节点的 `ENodePtr` 强引用即可在 undo 时原对象插回，id/指针不变，不需要序列化快照。
- **易测试**：构造命令后直接调用 `undo()`/`redo()` 即可断言，不依赖 UI。
- **Manager 精简**：只做 `execute` / `undo 一次` / `redo 一次` / 清空 / 计数。

## 建议的架构

### 1. ECommand 基类瘦身

建议改成类似：

```cpp
class COMMON_DLL ECommand : public Referenced   // 不再继承 ENode
{
public:
    virtual ~ECommand() = default;
    virtual void undo() = 0;   // 或返回 bool
    virtual void redo() = 0;
    virtual EString getDescription() const { return "Command"; } // 供菜单/日志显示
};
typedef ESmartPtr<ECommand> ECommandPtr;
```

去掉 `EDelegateUndoRedo`、`registUndoDelegate`、`m_delegateListUndo/Redo`、`m_serializedData`、`setState` 等——这些是为 EEditor2 的委托+快照模式服务的。如果要保留 `ECommand : public ENode` 也可以先不动，但没必要再为每个命令创建 `ENodeMeta` 和 id。

### 2. Manager 统一执行入口

推荐新增：

```cpp
void ECommandManager::executeCommand(ECommandPtr cmd); // 先 cmd->redo()，再入 undo 栈并清空 redo 栈
```

这样 UI 操作不再「先改数据再 push 命令」，避免命令逻辑与实际执行分叉。`processUndoOnce()` / `processRedoOnce()` 直接调用虚函数 `undo()` / `redo()`。现在的 `pushECommand` 可以保留为「已执行过的命令入栈」语义，或直接废弃统一走 `executeCommand`。

### 3. 命令只操作数据层

命令里只应调用 `ENode`/`EModel`/`ENodeMetaProperty` 的数据接口，不要依赖 `ImGUITree`、`ImGUIProperty` 这些 UI 类：

- **Add 命令**：持有 `ENodePtr parent`、`ENodePtr newNode`、插入索引 `index`；redo 插入，undo 移除。
- **Delete（深删）命令**：持有每个被删节点的 `ENodePtr` 强引用（防释放）、原 `parent` 强引用、原索引；undo 按记录顺序插回，redo 再移除。
- **Move 命令**：记录每项的 `oldParent/oldIndex/newParent/newIndex`，执行时先从旧父移除再按目标父/索引插入（注意祖先/后代同时选中、多选顺序等边界；不过当前 `EModel::OnChangeParentOfSelectin` 已有一套过滤规则可以复用）。
- **Property/Property 改名命令**：持有 `ENodePtr node`、属性名 `propName`、旧值 `EVariant oldValue`、新值 `EVariant newValue`；undo/redo 通过 `node->getOrCreatMeta()->getProperty(propName)->setPropertyValue(...)` 写回。`m_name` 改名也可以直接走这个命令（属性名 `m_name`）。

关于删除命令：当前 `EModel` 有浅删（子节点提升）和深删两种语义，建议**先只实现深删**，浅删的逆操作需要额外记录「子节点被提升到哪个位置」，等基础命令跑通再补。

另外注意：`ENode::removeChild` 目前不会清理被移除节点的 `m_model` 指针，也不会通知 UI；命令层最好统一封装「挂到模型/脱离模型」的动作，同时后续需要给模型/UI 加一个轻量的变更通知（或让树/属性面板每帧按模型刷新），保证 undo/redo 后界面同步更新。

### 4. 需要提前考虑的几个坑

1. **属性连续编辑会刷爆撤销栈**
   `ImGUIProperty` 现在每帧/每次输入都会 `setPropertyValueAndNotify`。不能每帧生成一条命令，建议：
   - UI 在控件交互结束时才提交命令（例如 InputText 用 `IsItemDeactivatedAfterEdit`，Drag/Slider 用 `IsItemDeactivatedAfterEdit`）；
   - 或者 Manager 支持同 key（nodeId + propName）的命令合并：`tryMergeWith(prev)` 更新 `newValue`、保留最早的 `oldValue`。
   - 前后值相同不要 push。

2. **命令持有强引用带来的内存与生命周期问题**
   删除命令持有被删子树强引用，撤销栈会阻止其释放；建议给 undo 栈设上限（例如 100 条），并**在新建文档 / 切换文档 / 关闭文档 / `EDocument::readFromFile` 时调用 `clearHistory()`**。否则旧文档的节点会被历史命令一直保活，甚至出现命令操作到已切换文档模型的问题。更进一步可以考虑每条文档独立持有一份命令历史，但初期全局 Manager + 切换时清空更简单。

3. **undo/redo 失败处理**
   `addChild`/`insertChild` 会因环、重复挂载等返回 false。命令执行要检查返回值并日志，undo/redo 返回 bool 或至少记录错误，避免栈状态和实际数据不一致。

4. **选中状态/展开状态**
   建议命令**不负责** UI 选择与展开状态（保持数据层纯粹）；可以在 undo 后由 UI 按受影响节点 id 做选中/刷新。若以后确实需要还原展开状态，再作为可选字段附加到命令中。

5. **文件组织**
   `LibCommon/Command/` 保留 `ECommand` 与 `ECommandManager`；具体命令放 `LibCommon/Command/Commands/`（如 `EPropertyChangeCommand.h/.cpp`、`ENodeAddCommand.h/.cpp`、`ENodeDeleteCommand.h/.cpp`、`ENodeMoveCommand.h/.cpp`）。命令依赖 `EModel/ENodeMetaProperty`，属于 LibCommon 层，UI 插件（PluginUIImgui）和以后 Plugin3DVsg 都可以复用。

### 5. 建议的落地顺序

1. 重构 `ECommand` 基类与 `ECommandManager`（虚函数 undo/redo + `executeCommand` + 更新现有 `test_ecommand_manager` 测试）。
2. 实现 `EPropertyChangeCommand`（含合并/交互结束提交），接入 `ImGUIProperty` 与 `ImGUITree` 改名。
3. 实现 `ENodeAddCommand`、`ENodeDeleteCommand`（深删）、`ENodeMoveCommand`，接入 `ImGUITree` 的新增、删除、拖拽移动。
4. 接入菜单/工具栏 Undo/Redo 按钮，以及 `EManager` 的文档新建/切换/关闭和 `EDocument::readFromFile` 时清空历史。
5. 为每个命令写单元测试：执行 → undo → redo 往返、连续多次操作交错 undo/redo、边界失败场景。

总体判断：方向正确，复杂度从「散落的委托 + 元数据包 + 序列化快照」收敛到「每操作一个类」，只要把上面几个边界定清楚，会比 EEditor2 的实现清晰很多。
