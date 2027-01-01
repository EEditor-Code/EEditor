#include "EModel.h"
#include <Command/ECmdAddNode.h>
#include <Command/ECmdCopyNode.h>
#include <Command/ECmdCopyWithSubNodes.h>
#include <Command/ECmdDeleteNode.h>
#include <Command/ECmdDeleteWithSubNodes.h>
#include <Command/ECmdManager.h>
#include <Command/ECmdMoveNode.h>
#include <Document/EManager.h>
#include <Node/ENodeVisitorFinder.h>
#include <algorithm>

namespace
{

/**复制节点反射属性值: 按属性名把 source 的属性值写入 dest, 跳过 m_id(副本保留新 id)。*/
void copyNodeProperties(const ENodePtr& source, const ENodePtr& dest)
{
    if (source == nullptr || dest == nullptr)
    {
        return;
    }
    ENodeMetaPtr srcMeta = source->getOrCreatMeta();
    ENodeMetaPtr dstMeta = dest->getOrCreatMeta();
    if (srcMeta == nullptr || dstMeta == nullptr)
    {
        return;
    }
    const size_t propCount = dstMeta->getPropertyCount();
    for (size_t i = 0; i < propCount; ++i)
    {
        ENodeMetaPropertyPtr dstProp = dstMeta->getProperty(static_cast<int>(i));
        if (dstProp == nullptr || dstProp->name == "m_id")
        {
            continue;
        }
        ENodeMetaPropertyPtr srcProp = srcMeta->getProperty(dstProp->name);
        if (srcProp == nullptr)
        {
            continue;
        }
        EVariant value;
        srcProp->getPropertyValue(value);
        dstProp->setPropertyValue(value);
    }
}

/**创建单个节点副本(同类工厂 + 复制反射属性, 不复制子节点); 失败返回空指针。*/
ENodePtr createNodeCopy(const ENodePtr& source)
{
    if (source == nullptr)
    {
        return ENodePtr();
    }
    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return ENodePtr();
    }
    ENodeMetaPtr srcMeta = source->getOrCreatMeta();
    EString className = srcMeta != nullptr ? srcMeta->getClassName() : EString();
    if (className.empty())
    {
        className = source->getType();
    }
    if (className.empty())
    {
        className = "ENode";
    }
    ENodePtr copy = manager->newNode(className);
    if (copy == nullptr)
    {
        ELOG_ERROR("EModel: create copy of type '%s' failed", className.c_str());
        return ENodePtr();
    }
    copyNodeProperties(source, copy);
    return copy;
}

/**深复制节点及其所有后代(递归); 任一子节点创建失败则跳过该子节点。*/
ENodePtr createNodeDeepCopy(const ENodePtr& source)
{
    ENodePtr copy = createNodeCopy(source);
    if (copy == nullptr)
    {
        return ENodePtr();
    }
    const size_t childCount = source->getChildCount();
    for (size_t i = 0; i < childCount; ++i)
    {
        ENodePtr childSource = source->getChild(static_cast<int>(i));
        if (childSource == nullptr)
        {
            continue;
        }
        ENodePtr childCopy = createNodeDeepCopy(childSource);
        if (childCopy != nullptr)
        {
            copy->addChild(childCopy);
        }
    }
    return copy;
}

} // namespace

EModel::EModel()
{
    m_root = new ENode();
    m_root->setName("Tree Root");
    m_root->setModel(this);
}

EModel::~EModel()
{
    if (m_root)
    {
        m_root->setModelRecursive(nullptr);
    }
}

ENodePtr EModel::getRoot()
{
    return m_root;
}

void EModel::setRoot(const ENodePtr& root)
{
    if (root == nullptr || root == m_root)
    {
        return;
    }
    if (m_root != nullptr)
    {
        m_root->setModelRecursive(nullptr);
    }
    m_selectedNodes.clear();
    m_root = root;
    m_root->setModelRecursive(this);
}

ENodePtr EModel::getNodeById(int id)
{
    if (!m_root || id < 0)
    {
        return nullptr;
    }

    ENodeVisitorFinder visitor;
    visitor.targetId = id;
    visitor.travelENode(m_root);
    return visitor.targetNode;
}

void EModel::OnAddChild(const ENodePtr& parent, const ENodePtr& node, int index)
{
    if (parent == nullptr || node == nullptr)
    {
        return;
    }
    if (index < 0)
    {
        index = parent->getChildIndex(node);
        if (index < 0)
        {
            return;
        }
    }
    ECmdManager* cmdManager = ECmdManager::instance();
    if (cmdManager == nullptr || cmdManager->isSuppressed())
    {
        return;
    }
    ECmdAddNodePtr cmd(new ECmdAddNode(parent, node, index));
    cmdManager->pushECmd(cmd);
}

void EModel::OnCopyNode()
{
    if (m_selectedNodes.empty())
    {
        ELOG_INFO("EModel::OnCopyNode: no selected node");
        return;
    }

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();

    // 取选中节点强引用快照: 复制插入过程中选中集合保持不变。
    const std::vector<ENodePtr> selected = m_selectedNodes;
    std::vector<ECmdCopyNode::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(selected.size());
    }
    size_t copied = 0;
    for (const ENodePtr& source : selected)
    {
        if (source == nullptr || source->getParentCount() == 0)
        {
            continue; // 根/游离节点没有父节点, 无法插入到其下方
        }
        ENode* parentRaw = source->getParent(0);
        if (parentRaw == nullptr)
        {
            continue;
        }
        ENodePtr parent(parentRaw);
        const int index = parent->getChildIndex(source);
        if (index < 0)
        {
            continue;
        }

        // 浅复制: 只复制节点本身及其反射属性(不复制子节点; m_id 跳过, 副本保留新 id)。
        ENodePtr copy = createNodeCopy(source);
        if (copy == nullptr)
        {
            continue;
        }

        // 插入到源节点正下方(同一父节点中的下一个位置); insertChild 自动绑定 model。
        const int insertIndex = index + 1;
        if (!parent->insertChild(insertIndex, copy))
        {
            ELOG_ERROR("EModel::OnCopyNode: insert copy '%s' under '%s' failed",
                       copy->getName().c_str(), parent->getName().c_str());
            continue;
        }
        ++copied;
        if (recordCmd)
        {
            ECmdCopyNode::Entry entry;
            entry.parent = parent;
            entry.node = copy;
            entry.index = insertIndex;
            entries.push_back(std::move(entry));
        }
    }
    ELOG_INFO("EModel::OnCopyNode: copied %zu of %zu selected node(s)",
              copied, selected.size());

    // 函数末尾: 本次复制(多选也只)构造一个 ECmdCopyNode 命令入栈。
    if (recordCmd && cmdManager != nullptr && !entries.empty())
    {
        ECmdCopyNodePtr cmd(new ECmdCopyNode(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
}

void EModel::OnCopyWithSubNodes()
{
    if (m_selectedNodes.empty())
    {
        ELOG_INFO("EModel::OnCopyWithSubNodes: no selected node");
        return;
    }

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();

    // 取选中节点快照; 过滤祖先也在选中集合中的后代, 只对顶层被选节点整棵子树复制。
    const std::vector<ENodePtr> selected = m_selectedNodes;
    std::vector<ENodePtr> topNodes;
    topNodes.reserve(selected.size());
    for (const ENodePtr& node : selected)
    {
        if (node == nullptr || node->getParentCount() == 0)
        {
            continue; // 根/游离节点无法插入到其下方
        }
        bool ancestorSelected = false;
        ENode* cur = node->getParent(0);
        int guard = 0;
        while (cur != nullptr && guard++ < 1000)
        {
            for (const ENodePtr& other : selected)
            {
                if (other != nullptr && other.get() == cur)
                {
                    ancestorSelected = true;
                    break;
                }
            }
            if (ancestorSelected)
            {
                break;
            }
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
        }
        if (!ancestorSelected)
        {
            topNodes.push_back(node);
        }
    }

    std::vector<ECmdCopyWithSubNodes::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(topNodes.size());
    }
    size_t copied = 0;
    for (const ENodePtr& source : topNodes)
    {
        ENode* parentRaw = source->getParent(0);
        if (parentRaw == nullptr)
        {
            continue;
        }
        ENodePtr parent(parentRaw);
        const int index = parent->getChildIndex(source);
        if (index < 0)
        {
            continue;
        }

        // 深复制: 复制节点本身及其整棵子树。
        ENodePtr copy = createNodeDeepCopy(source);
        if (copy == nullptr)
        {
            continue;
        }

        // 插入到源节点正下方; insertChild 自动递归绑定 model。
        const int insertIndex = index + 1;
        if (!parent->insertChild(insertIndex, copy))
        {
            ELOG_ERROR("EModel::OnCopyWithSubNodes: insert copy '%s' under '%s' failed",
                       copy->getName().c_str(), parent->getName().c_str());
            continue;
        }
        ++copied;
        if (recordCmd)
        {
            ECmdCopyWithSubNodes::Entry entry;
            entry.parent = parent;
            entry.node = copy;
            entry.index = insertIndex;
            entries.push_back(std::move(entry));
        }
    }
    ELOG_INFO("EModel::OnCopyWithSubNodes: copied %zu of %zu selected node(s)",
              copied, topNodes.size());

    // 函数末尾: 本次复制(多选也只)构造一个 ECmdCopyWithSubNodes 命令入栈。
    if (recordCmd && cmdManager != nullptr && !entries.empty())
    {
        ECmdCopyWithSubNodesPtr cmd(new ECmdCopyWithSubNodes(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
}

void EModel::OnSelectionChanged(const std::vector<ENodePtr>& selectedNodes)
{
    m_selectedNodes = selectedNodes;
}

void EModel::OnDeleteSelection()
{
    if (m_selectedNodes.empty())
    {
        return;
    }

    // 浅删: 只移除选中节点本身，直接子节点按原顺序提升到父节点原位置。
    // 按操作前树深度升序处理，父子同时选中时先处理祖先，保证子节点先被提升。
    std::vector<ENodePtr> items;
    items.reserve(m_selectedNodes.size());
    for (const ENodePtr& item : m_selectedNodes)
    {
        if (item != nullptr && item->getParentCount() > 0)
        {
            items.push_back(item);
        }
    }
    auto depthOf = [](ENode* item) -> int
    {
        int depth = 0;
        ENode* cur = item != nullptr && item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        while (cur != nullptr && depth < 1000)
        {
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
            ++depth;
        }
        return depth;
    };
    std::stable_sort(items.begin(), items.end(),
                     [&depthOf](const ENodePtr& a, const ENodePtr& b)
                     {
                         return depthOf(a.get()) < depthOf(b.get());
                     });

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();
    std::vector<ECmdDeleteNode::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(items.size());
    }

    std::vector<ENode*> removed;
    for (const ENodePtr& itemRef : items)
    {
        ENode* item = itemRef.get();
        if (item == nullptr || item->getParentCount() == 0)
        {
            continue;
        }
        ENode* parent = item->getParent(0);
        if (parent == nullptr)
        {
            continue;
        }
        int row = parent->getChildIndex(itemRef);
        if (row < 0)
        {
            continue;
        }

        // 先把直接子节点按原顺序提升到父节点原索引位置。
        std::vector<ENodePtr> children;
        children.reserve(item->getChildCount());
        for (size_t i = 0; i < item->getChildCount(); ++i)
        {
            children.push_back(item->getChild(i));
        }

        ECmdDeleteNode::Entry entry;
        if (recordCmd)
        {
            entry.parent = ENodePtr(parent);
            entry.node = itemRef;
            entry.index = row;
            entry.children = children;
        }

        for (size_t k = 0; k < children.size(); ++k)
        {
            if (item->removeChild(children[k]))
            {
                parent->insertChild(row + static_cast<int>(k), children[k]);
            }
        }

        if (parent->removeChild(itemRef))
        {
            if (item->getParentCount() == 0)
            {
                item->setModelRecursive(nullptr); // 彻底脱离模型: 递归解除 model 绑定
            }
            removed.push_back(item);
            if (recordCmd)
            {
                entries.push_back(std::move(entry));
            }
        }
    }

    if (removed.empty())
    {
        return;
    }

    // 只清理被删节点自身的选择状态(子节点已提升存活，保留其选择状态)。
    m_selectedNodes.erase(
        std::remove_if(m_selectedNodes.begin(), m_selectedNodes.end(),
                       [&removed](const ENodePtr& item)
                       {
                           if (item == nullptr)
                           {
                               return true;
                           }
                           for (ENode* r : removed)
                           {
                               if (r == item.get())
                               {
                                   return true;
                               }
                           }
                           return false;
                       }),
        m_selectedNodes.end());

    // 函数末尾: 本次浅删(多选也只)构造一个 ECmdDeleteNode 命令入栈。
    if (recordCmd && !entries.empty())
    {
        ECmdDeleteNodePtr cmd(new ECmdDeleteNode(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
}

void EModel::OnDeleteSelectionWithSubNodes()
{
    if (m_selectedNodes.empty())
    {
        return;
    }

    // 取快照: 后续移除会修改 m_selectedNodes，同时持有强引用保证节点存活。
    const std::vector<ENodePtr> selected = m_selectedNodes;

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();
    std::vector<ECmdDeleteWithSubNodes::Entry> entries;
    if (recordCmd)
    {
        entries.reserve(selected.size());
    }

    // 查找所有选中节点的公共父节点: 全部选中节点父节点相同则统一从该父移除，
    // 父节点不同时退回逐个使用节点自身父节点移除。
    ENode* commonParent = nullptr;
    bool firstParent = true;
    bool hasCommonParent = true;
    for (const ENodePtr& item : selected)
    {
        if (item == nullptr)
        {
            continue;
        }
        ENode* parent = item->getParentCount() > 0
            ? item->getParent(0) : nullptr;
        if (firstParent)
        {
            commonParent = parent;
            firstParent = false;
        }
        else if (parent != commonParent)
        {
            hasCommonParent = false;
        }
    }

    std::vector<ENode*> removed;
    if (hasCommonParent && commonParent != nullptr)
    {
        for (const ENodePtr& item : selected)
        {
            if (item == nullptr)
            {
                continue;
            }
            const int row = commonParent->getChildIndex(item);
            if (commonParent->removeChild(item))
            {
                removed.push_back(item.get());
                if (recordCmd && row >= 0)
                {
                    ECmdDeleteWithSubNodes::Entry entry;
                    entry.parent = ENodePtr(commonParent);
                    entry.node = item;
                    entry.index = row;
                    entries.push_back(std::move(entry));
                }
            }
        }
    }
    else
    {
        for (const ENodePtr& item : selected)
        {
            if (item == nullptr)
            {
                continue;
            }
            ENode* parent = item->getParentCount() > 0
                ? item->getParent(0) : nullptr;
            if (parent == nullptr)
            {
                continue;
            }
            const int row = parent->getChildIndex(item);
            if (parent->removeChild(item))
            {
                removed.push_back(item.get());
                if (recordCmd && row >= 0)
                {
                    ECmdDeleteWithSubNodes::Entry entry;
                    entry.parent = ENodePtr(parent);
                    entry.node = item;
                    entry.index = row;
                    entries.push_back(std::move(entry));
                }
            }
        }
    }

    if (removed.empty())
    {
        return;
    }

    // 被删节点彻底脱离模型: 递归解除自身及子树的 model 绑定(多父仍挂别处时保留)。
    for (ENode* removedNode : removed)
    {
        if (removedNode != nullptr && removedNode->getParentCount() == 0)
        {
            removedNode->setModelRecursive(nullptr);
        }
    }

    // 清理选择集: 被删节点及其后代退出选择。
    auto isRemovedOrDescendant = [&removed](ENode* item) -> bool
    {
        ENode* cur = item;
        int guard = 0;
        while (cur != nullptr && guard++ < 1000)
        {
            for (ENode* r : removed)
            {
                if (r == cur)
                {
                    return true;
                }
            }
            cur = cur->getParentCount() > 0 ? cur->getParent(0) : nullptr;
        }
        return false;
    };
    m_selectedNodes.erase(
        std::remove_if(m_selectedNodes.begin(), m_selectedNodes.end(),
                       [&isRemovedOrDescendant](const ENodePtr& item)
                       {
                           return item == nullptr
                               || isRemovedOrDescendant(item.get());
                       }),
        m_selectedNodes.end());

    // 函数末尾: 本次深删(多选也只)构造一个 ECmdDeleteWithSubNodes 命令入栈。
    if (recordCmd && !entries.empty())
    {
        ECmdDeleteWithSubNodesPtr cmd(
            new ECmdDeleteWithSubNodes(std::move(entries)));
        cmdManager->pushECmd(cmd);
    }
}

void EModel::OnChangeParentOfSelectin(const ENodePtr& newParent)
{
    if (newParent == nullptr || m_selectedNodes.empty())
    {
        return;
    }

    // 过滤可迁移的选中节点: 跳过空指针、新父节点自身、根/游离节点、
    // 会形成父子环的目标(新父节点是自己的后代)以及已在目标父节点下的节点。
    ENode* newParentRaw = newParent.get();
    std::vector<ENodePtr> movedNodes;
    movedNodes.reserve(m_selectedNodes.size());
    for (const ENodePtr& item : m_selectedNodes)
    {
        if (item == nullptr || item.get() == newParentRaw)
        {
            continue;
        }
        if (item->getParentCount() == 0)
        {
            continue;
        }
        if (newParent->isChildOf(item))
        {
            continue;
        }
        if (item->getParent(0) == newParentRaw)
        {
            continue;
        }
        movedNodes.push_back(item);
    }
    if (movedNodes.empty())
    {
        return;
    }

    ECmdManager* cmdManager = ECmdManager::instance();
    const bool recordCmd = cmdManager != nullptr && !cmdManager->isSuppressed();

    // 先逐节点从旧父移除(取移除时刻的当前 oldIndex), 再依次挂到新父节点末尾。
    std::vector<ENodePtr> removedNodes;
    removedNodes.reserve(movedNodes.size());
    std::vector<ECmdMoveNode::Entry> entries;
    entries.reserve(movedNodes.size());
    for (const ENodePtr& item : movedNodes)
    {
        if (item == nullptr || item->getParentCount() == 0)
        {
            continue;
        }
        ENode* oldParentRaw = item->getParent(0);
        if (oldParentRaw == nullptr)
        {
            continue;
        }
        const int oldIndex = oldParentRaw->getChildIndex(item);
        if (oldIndex < 0)
        {
            continue;
        }
        ENodePtr oldParent(oldParentRaw);
        if (!oldParent->removeChild(item))
        {
            ELOG_ERROR("EModel::OnChangeParentOfSelectin: remove node '%s' from '%s' failed",
                       item->getName().c_str(), oldParent->getName().c_str());
            continue;
        }
        removedNodes.push_back(item);

        ECmdMoveNode::Entry entry;
        entry.node = item;
        entry.oldParent = oldParent;
        entry.oldIndex = oldIndex;
        entry.newParent = newParent;
        entries.push_back(std::move(entry));
    }

    std::vector<ECmdMoveNode::Entry> finalEntries;
    if (recordCmd)
    {
        finalEntries.reserve(entries.size());
    }
    for (size_t i = 0; i < removedNodes.size(); ++i)
    {
        const ENodePtr& item = removedNodes[i];
        const int newIndex = static_cast<int>(newParent->getChildCount());
        if (!newParent->addChild(item))
        {
            ELOG_ERROR("EModel::OnChangeParentOfSelectin: add node '%s' under '%s' failed",
                       item->getName().c_str(), newParent->getName().c_str());
            continue;
        }
        if (recordCmd && i < entries.size())
        {
            entries[i].newIndex = newIndex;
            finalEntries.push_back(std::move(entries[i]));
        }
    }

    // 函数末尾: 本次移动(多选也只)构造一个 ECmdMoveNode 命令入栈。
    if (recordCmd && cmdManager != nullptr && !finalEntries.empty())
    {
        ECmdMoveNodePtr cmd(new ECmdMoveNode(std::move(finalEntries)));
        cmdManager->pushECmd(cmd);
    }
}

const std::vector<ENodePtr>& EModel::getSelectedNodes() const
{
    return m_selectedNodes;
}

ENodePtr EModel::getLastSelection() const
{
    if (m_selectedNodes.empty())
    {
        return nullptr;
    }
    return m_selectedNodes.back();
}
