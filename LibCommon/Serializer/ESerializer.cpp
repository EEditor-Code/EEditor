#include "ESerializer.h"
#include "ESerializeDataReader.h"
#include "ESerializeDataWriter.h"

#include <Document/EManager.h>
#include <ECommonDefines.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaProperty.h>
#include <Node/ENodeVisitor.h>

#include <cstddef>
#include <map>
#include <set>
#include <vector>

namespace
{

/**运行时指针类属性(typeName): 节点指针与裸指针属性只存运行时地址, 不参与序列化。*/
bool isRuntimePointerTypeName(const EString& typeName)
{
    return typeName == "ENodePtr" || typeName == "intptr_t";
}

/**节点收集访问器: 深度优先遍历 item 树, 去重收集全部节点。
 *  多父/共享子节点只收集一次(首次进入后再次访问返回 false 剪枝, 不下钻其子树);
 *  节点表顺序为先序: 根在首条, 父在子之前。*/
class ESerializerNodeVisitor : public ENodeVisitor
{
public:
    bool handleENode(ENodePtr item, int depth, ENodePtr parentNode) override
    {
        (void)depth;
        (void)parentNode;

        if (item == nullptr || m_visited.count(item.get()) != 0)
        {
            return false; // 已访问过: 不重复收集, 也不再遍历其子树
        }
        m_visited.insert(item.get());
        nodes.push_back(item);
        return true;
    }

    std::vector<ENodePtr> nodes; ///< 收集到的节点表(先序)

private:
    std::set<ENode*> m_visited; ///< 已收集节点(按地址去重)
};

} // namespace

ESerializer* ESerializer::m_instance = nullptr;

ESerializer::ESerializer()
{
}

ESerializer::~ESerializer()
{
}

ESerializer* ESerializer::instance()
{
    if (m_instance == nullptr)
    {
        m_instance = new ESerializer();
    }
    return m_instance;
}

bool ESerializer::serialToData(ENode* root, std::vector<uint8_t>& out)
{
    if (root == nullptr)
    {
        return false;
    }

    // 步骤 1：通过访问器深度优先遍历 item 树(共享子节点去重), 得到节点表(先序: 根在首条)。
    ESerializerNodeVisitor visitor;
    visitor.travelENode(ENodePtr(root));

    std::vector<uint8_t> data;
    ESerializeDataWriter writer(data);

    // 步骤 2：写节点表: [nodeCount] + 各节点记录 [id][类名][可序列化属性数] + 各属性 [名称][类型名][值]。
    writer.writeValue(static_cast<int>(visitor.nodes.size()));
    for (const ENodePtr& node : visitor.nodes)
    {
        ENodeMetaPtr meta = node->getOrCreatMeta();
        writer.writeValue(node->getId());
        writer.writeString(meta ? meta->getClassName() : EString());

        const size_t propCount = meta ? meta->getPropertyCount() : 0;

        // 跳过运行时指针属性(ENodePtr / intptr_t), 避免落盘悬垂指针。
        size_t serializableCount = 0;
        for (size_t i = 0; i < propCount; ++i)
        {
            ENodeMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
            if (prop && !isRuntimePointerTypeName(prop->typeName))
            {
                ++serializableCount;
            }
        }
        writer.writeValue(static_cast<int>(serializableCount));

        for (size_t i = 0; i < propCount; ++i)
        {
            ENodeMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
            if (!prop || isRuntimePointerTypeName(prop->typeName))
            {
                continue;
            }

            writer.writeString(prop->name);
            writer.writeString(prop->typeName);

            EVariant value;
            prop->getPropertyValue(value);
            writer.writeVariant(value);
        }
    }

    // 步骤 3：写父子关系边表: [pairCount] + pairCount × [parentId][childId]。
    // 按节点表顺序、节点内按子索引顺序写边 → 子节点顺序与多父拓扑均保留。
    int pairCount = 0;
    for (const ENodePtr& node : visitor.nodes)
    {
        pairCount += static_cast<int>(node->getChildCount());
    }
    writer.writeValue(pairCount);

    for (const ENodePtr& node : visitor.nodes)
    {
        for (size_t i = 0; i < node->getChildCount(); ++i)
        {
            ENodePtr child = node->getChild(static_cast<int>(i));
            if (child != nullptr)
            {
                writer.writeValue(node->getId());
                writer.writeValue(child->getId());
            }
        }
    }

    out.swap(data);
    return true;
}

ENodePtr ESerializer::unserialFromData(const std::vector<uint8_t>& data)
{
    ESerializeDataReader r(data);
    if (!r.ok())
    {
        return nullptr;
    }

    int nodeCount = 0;
    if (!r.readValue(nodeCount) || nodeCount <= 0)
    {
        return nullptr;
    }

    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return nullptr;
    }

    std::map<int, ENodePtr> idMap;
    ENodePtr root;

    // 步骤 1：按节点表依次重建各节点(先序: 首条为根), 恢复 ID 与属性。
    for (int i = 0; i < nodeCount; ++i)
    {
        int savedId = 0;
        EString className;
        int propCount = 0;
        if (!r.readValue(savedId) || !r.readString(className)
            || !r.readValue(propCount) || propCount < 0)
        {
            return nullptr;
        }

        ENodePtr item = manager->newNode(className);
        if (item == nullptr)
        {
            ELOG_ERROR("ESerializer::unserialFromData: unknown type '%s'",
                       className.c_str());
            return nullptr;
        }

        item->setId(savedId);

        ENodeMetaPtr meta = item->getOrCreatMeta();
        for (int p = 0; p < propCount; ++p)
        {
            EString propName;
            EString propTypeName;
            EVariant propValue;
            if (!r.readString(propName) || !r.readString(propTypeName)
                || !r.readVariant(propValue))
            {
                return nullptr;
            }

            // 与 serialToData 对应: 跳过运行时指针属性(ENodePtr / 旧数据中可能存在的 intptr_t)
            if (isRuntimePointerTypeName(propTypeName))
            {
                continue;
            }

            ENodeMetaPropertyPtr prop = meta ? meta->getProperty(propName)
                                             : ENodeMetaPropertyPtr();
            if (prop)
            {
                // 反序列化恢复属性: 走 setPropertyValue(仅设值, 不通知 model)
                prop->setPropertyValue(propValue);
            }
            else if (meta)
            {
                // 前向扩展: 文件里多出的属性按值类型注册
                meta->addProperty(propName, propValue);
            }
        }

        idMap[savedId] = item;
        if (i == 0)
        {
            root = item; // 先序节点表首条即根
        }
    }

    // 步骤 2：按边表重建父子关系(边序即写入顺序 → 子节点顺序与多父拓扑还原)。
    int pairCount = 0;
    if (!r.readValue(pairCount) || pairCount < 0)
    {
        return nullptr;
    }
    for (int i = 0; i < pairCount; ++i)
    {
        int parentId = 0;
        int childId = 0;
        if (!r.readValue(parentId) || !r.readValue(childId))
        {
            return nullptr;
        }

        auto parentIt = idMap.find(parentId);
        auto childIt = idMap.find(childId);
        if (parentIt != idMap.end() && childIt != idMap.end())
        {
            parentIt->second->addChild(childIt->second);
        }
    }

    // 步骤 3：NODE_REF 属性按 id 回填目标指针(仅回填本树内存在的节点; 其余保持未解析态)。
    for (const auto& idEntry : idMap)
    {
        ENodePtr node = idEntry.second;
        if (node == nullptr)
        {
            continue;
        }
        ENodeMetaPtr meta = node->getOrCreatMeta();
        if (meta == nullptr)
        {
            continue;
        }
        const size_t propCount = meta->getPropertyCount();
        for (size_t i = 0; i < propCount; ++i)
        {
            ENodeMetaPropertyPtr prop = meta->getProperty(static_cast<int>(i));
            if (!prop || prop->value.m_type != EVariant::NODE_REF)
            {
                continue;
            }
            ENodeRef ref = prop->value.to_ENodeRef();
            if (ref.isResolved())
            {
                continue;
            }
            auto targetIt = idMap.find(ref.getId());
            if (targetIt == idMap.end())
            {
                continue;
            }
            if (ref.resolve(targetIt->second.get()))
            {
                prop->setPropertyValue(EVariant(ref));
            }
        }
    }

    return root;
}
