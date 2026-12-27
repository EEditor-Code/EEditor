#include "test_serializer.h"
#include "test_check.h"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include <Document/EManager.h>
#include <ENodeDemo.h>
#include <FileInfo/EFileInfo.h>
#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaFunction.h>
#include <Node/ENodeMetaProperty.h>
#include <Node/ENodeRef.h>
#include <Serializer/ESerializer.h>
#include <Variant/EVariant.h>

namespace
{

/**序列化测试用节点: 声明全部可序列化 EVariant 类型的 ui 属性,
 *  以及应被序列化器跳过的运行时指针属性(ENodePtr / intptr_t)。*/
class SerializerTestNode : public ENode
{
public:
    SerializerTestNode()
    {
        m_type = "SerializerTestNode";

        // 基类 ENode 构造时已建立 meta(m_id/m_name/m_type), 此处改为本类并追加测试属性。
        ENodeMetaPtr meta = getOrCreatMeta();
        meta->setClassName("SerializerTestNode");
        meta->setParentClassNames({ "ENode", "Referenced" });

        addProp(meta, "ui_int", "int",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_int = v.to_int(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_int; });
        addProp(meta, "ui_long", "long",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_long = v.to_long(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_long; });
        addProp(meta, "ui_double", "double",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_double = v.to_double(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_double; });
        addProp(meta, "ui_bool", "bool",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_bool = v.to_bool(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_bool; });
        addProp(meta, "ui_string", "EString",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_string = v.to_EString(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_string; });
        addProp(meta, "ui_vec2", "EVec2",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_vec2 = v.to_EVec2(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_vec2; });
        addProp(meta, "ui_vec3", "EVec3",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_vec3 = v.to_EVec3(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_vec3; });
        addProp(meta, "ui_vec4", "EVec4",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_vec4 = v.to_EVec4(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_vec4; });
        addProp(meta, "ui_color", "EColor",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_color = v.to_EColor(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_color; });
        addProp(meta, "ui_matrix", "EMatrix4x4",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_matrix = v.to_EMatrix4x4(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_matrix; });
        addProp(meta, "ui_intList", "EIntList",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_intList = v.to_EIntList(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_intList; });
        addProp(meta, "ui_doubleList", "EDoubleList",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_doubleList = v.to_EDoubleList(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_doubleList; });
        addProp(meta, "ui_stringList", "EStringList",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_stringList = v.to_EStringList(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_stringList; });
        addProp(meta, "ui_boolList", "EBoolList",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_boolList = v.to_EBoolList(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_boolList; });
        addProp(meta, "ui_variant", "Variant",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_variant = v; },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_variant; });
        addProp(meta, "ui_emptyVariant", "Variant",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_emptyVariant = v; },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_emptyVariant; });
        addProp(meta, "ui_nodeRef", "ENodeRef",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_nodeRef = v.to_ENodeRef(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_nodeRef; });
        addProp(meta, "ui_fileInfo", "EFileInfo",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_fileInfo = v.to_EFileInfo(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_fileInfo; });
        // 运行时指针属性: 序列化时按 typeName 跳过, 不落盘
        addProp(meta, "ui_nodePtr", "ENodePtr",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_nodePtr = v.to_ENodePtr(); },
            [](intptr_t owner, EVariant& v) { v = nodeOf(owner)->m_nodePtr; });
        addProp(meta, "ui_intptr", "intptr_t",
            [](intptr_t owner, const EVariant& v) { nodeOf(owner)->m_raw = v.to_intptr_t(); },
            [](intptr_t owner, EVariant& v) { v = rawToVariant(nodeOf(owner)->m_raw); });
    }

    int m_int = 0;
    long m_long = 0;
    double m_double = 0.0;
    bool m_bool = false;
    EString m_string;
    EVec2 m_vec2;
    EVec3 m_vec3;
    EVec4 m_vec4;
    EColor m_color;
    EMatrix4x4 m_matrix;
    EIntList m_intList;
    EDoubleList m_doubleList;
    EStringList m_stringList;
    EBoolList m_boolList;
    EVariant m_variant;
    EVariant m_emptyVariant;
    ENodeRef m_nodeRef;
    EFileInfo m_fileInfo{ "D:/tmp/serializer_test_file.txt" };
    ENodePtr m_nodePtr;
    intptr_t m_raw = 0;

private:
    static SerializerTestNode* nodeOf(intptr_t owner)
    {
        return reinterpret_cast<SerializerTestNode*>(owner);
    }

    /**构造 typeName="intptr_t" 属性使用的 NODE_PTR 形态 EVariant。*/
    static EVariant rawToVariant(intptr_t raw)
    {
        EVariant v;
        v.clear();
        v.m_type = EVariant::NODE_PTR;
        v.value_ptr = raw;
        return v;
    }

    void addProp(const ENodeMetaPtr& meta, const EString& name,
                 const EString& typeName,
                 ENodeMetaProperty::Fun_setProperty setFun,
                 ENodeMetaProperty::Fun_getProperty getFun)
    {
        ENodeMetaPropertyPtr prop(new ENodeMetaProperty());
        prop->name = name;
        prop->typeName = typeName;
        prop->m_owner = reinterpret_cast<intptr_t>(this);
        prop->m_funSetProperty = setFun;
        prop->m_funGetProperty = getFun;
        EVariant value;
        prop->getPropertyValue(value); // 经 getter 初始化缓存值
        meta->addProperty(prop);
    }
};

/**SerializerTestNode 的工厂函数(供 EManager::newNode 反序列化创建节点)。*/
class SerializerTestFactoryFun : public ENodeMetaFunction
{
protected:
    void callInternal(intptr_t nodePtr, ...) override
    {
        va_list args;
        va_start(args, nodePtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        SerializerTestNode* newNode = new SerializerTestNode();
        *valueReturn = reinterpret_cast<intptr_t>(newNode);

        va_end(args);
    }
};

/**将 SerializerTestNode 类型注册到 EManager 类型树(仅注册一次)。*/
void registerSerializerTestType()
{
    static bool registered = false;
    if (registered)
    {
        return;
    }

    EManager* manager = EManager::instance();
    if (manager == nullptr)
    {
        return;
    }

    ENodePtr type(new ENode());
    type->setName("SerializerTestNode");
    ENodeMetaPtr meta = type->getOrCreatMeta();
    meta->setClassName("SerializerTestNode");
    meta->setParentClassNames({ "ENode", "Referenced" });

    ENodeMetaFunctionPtr factory(new SerializerTestFactoryFun());
    factory->setName("SerializerTestNode_Fun_factory");
    factory->setFunType(ENodeMetaFunction::FunType::CONSTRUCTOR);
    meta->addFunction(factory);

    manager->addToNodeTypeRoot(type);
    registered = true;
}

/**递归比较两棵树: id/名称/类型/类名/子节点数量与顺序完全一致。*/
bool sameTree(ENode* expected, ENode* actual)
{
    if (expected == nullptr || actual == nullptr)
    {
        return expected == actual;
    }
    if (expected->getId() != actual->getId())
    {
        return false;
    }
    if (expected->getName() != actual->getName())
    {
        return false;
    }
    if (expected->getType() != actual->getType())
    {
        return false;
    }
    if (expected->getOrCreatMeta()->getClassName()
        != actual->getOrCreatMeta()->getClassName())
    {
        return false;
    }
    if (expected->getChildCount() != actual->getChildCount())
    {
        return false;
    }
    for (size_t i = 0; i < expected->getChildCount(); ++i)
    {
        ENodePtr expectedChild = expected->getChild(static_cast<int>(i));
        ENodePtr actualChild = actual->getChild(static_cast<int>(i));
        if (!sameTree(expectedChild.get(), actualChild.get()))
        {
            return false;
        }
    }
    return true;
}

void testSerializerInstanceAndNullRoot()
{
    ESerializer* serializer = ESerializer::instance();
    CHECK(serializer != nullptr);
    CHECK(ESerializer::instance() == serializer);

    std::vector<uint8_t> data;
    CHECK(!serializer->serialToData(nullptr, data));
    CHECK(data.empty());

    std::vector<uint8_t> emptyData;
    CHECK(serializer->unserialFromData(emptyData) == nullptr);

    // 根节点类名未注册: 序列化成功, 反序列化因 newNode 失败返回空。
    ENodePtr unknownRoot(new ENode());
    unknownRoot->setName("UnknownRoot");
    unknownRoot->getOrCreatMeta()->setClassName("NoSuchSerializerClass");

    std::vector<uint8_t> unknownData;
    CHECK(serializer->serialToData(unknownRoot.get(), unknownData));
    CHECK(!unknownData.empty());
    CHECK(serializer->unserialFromData(unknownData) == nullptr);
}

void testSerializerMalformedData()
{
    ESerializer* serializer = ESerializer::instance();

    ENodePtr root(new ENode());
    root->setName("MalformedRoot");

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(root.get(), data));
    CHECK(data.size() > sizeof(int) * 3);

    // 任意前缀截断都应安全失败(不崩溃)并返回空指针。
    bool allTruncatedFailed = true;
    for (size_t len = 0; len < data.size(); ++len)
    {
        std::vector<uint8_t> truncated(
            data.begin(), data.begin() + static_cast<std::ptrdiff_t>(len));
        if (serializer->unserialFromData(truncated) != nullptr)
        {
            allTruncatedFailed = false;
        }
    }
    CHECK(allTruncatedFailed);

    // nodeCount <= 0: 首个 int 即节点数。
    {
        std::vector<uint8_t> zeroCount(data);
        const int zero = 0;
        std::memcpy(zeroCount.data(), &zero, sizeof(zero));
        CHECK(serializer->unserialFromData(zeroCount) == nullptr);

        std::vector<uint8_t> negativeCount(data);
        const int negative = -1;
        std::memcpy(negativeCount.data(), &negative, sizeof(negative));
        CHECK(serializer->unserialFromData(negativeCount) == nullptr);
    }

    // propCount < 0: 位于 [nodeCount][id][className 长度 + 字节] 之后。
    {
        std::vector<uint8_t> negativePropCount(data);
        const EString className = root->getOrCreatMeta()->getClassName();
        const size_t offset =
            sizeof(int) + sizeof(int) + sizeof(int) + className.size();
        CHECK(offset + sizeof(int) <= negativePropCount.size());
        if (offset + sizeof(int) <= negativePropCount.size())
        {
            const int negative = -1;
            std::memcpy(negativePropCount.data() + offset,
                        &negative, sizeof(negative));
            CHECK(serializer->unserialFromData(negativePropCount) == nullptr);
        }
    }

    // pairCount < 0: 根节点无子节点, 数据末尾即 pairCount。
    {
        std::vector<uint8_t> negativePairCount(data);
        CHECK(negativePairCount.size() >= sizeof(int));
        const int negative = -1;
        std::memcpy(negativePairCount.data()
                        + negativePairCount.size() - sizeof(int),
                    &negative, sizeof(negative));
        CHECK(serializer->unserialFromData(negativePairCount) == nullptr);
    }
}

void testSerializerSingleNode()
{
    ESerializer* serializer = ESerializer::instance();

    ENodePtr root(new ENode());
    root->setName("SingleRoot");
    root->setDescription("description is not serialized");

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(root.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    CHECK(restored.get() != root.get());
    CHECK(restored->getId() == root->getId());
    CHECK(restored->getName() == "SingleRoot");
    CHECK(restored->getType() == root->getType());
    CHECK(restored->getChildCount() == 0);
    CHECK(restored->getParentCount() == 0);
    CHECK(restored->getOrCreatMeta()->getClassName() == "ENode");
    CHECK(restored->getOrCreatMeta()->getProperty("m_name") != nullptr);

    // 恢复 id 后 EID 计数器推进, 新建节点不得与已恢复 id 撞号。
    ENodePtr fresh(new ENode());
    CHECK(fresh->getId() > root->getId());

    // 再次序列化应得到完全相同的字节流。
    std::vector<uint8_t> dataAgain;
    CHECK(serializer->serialToData(restored.get(), dataAgain));
    CHECK(data == dataAgain);
}

void testSerializerTreeTopology()
{
    ESerializer* serializer = ESerializer::instance();

    ENodePtr root(new ENode());
    root->setName("Root");
    ENodePtr a(new ENode());
    a->setName("A");
    ENodePtr b(new ENode());
    b->setName("B");
    ENodePtr c(new ENode());
    c->setName("C");
    ENodePtr a1(new ENode());
    a1->setName("A1");
    ENodePtr a2(new ENode());
    a2->setName("A2");
    ENodePtr c1(new ENode());
    c1->setName("C1");
    ENodePtr a2Leaf(new ENode());
    a2Leaf->setName("A2Leaf");

    CHECK(root->addChild(a));
    CHECK(root->addChild(b));
    CHECK(root->addChild(c));
    CHECK(a->addChild(a1));
    CHECK(a->addChild(a2));
    CHECK(c->addChild(c1));
    CHECK(a2->addChild(a2Leaf));

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(root.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    CHECK(sameTree(root.get(), restored.get()));
    CHECK(restored->getName() == "Root");
    CHECK(restored->getParentCount() == 0);

    // 子节点顺序保持
    CHECK(restored->getChildCount() == 3);
    CHECK(restored->getChild(0)->getName() == "A");
    CHECK(restored->getChild(1)->getName() == "B");
    CHECK(restored->getChild(2)->getName() == "C");

    // 父指针重建正确
    ENodePtr restoredA = restored->getChild(0);
    CHECK(restoredA->getChildCount() == 2);
    CHECK(restoredA->getChild(0)->getName() == "A1");
    CHECK(restoredA->getChild(1)->getName() == "A2");
    CHECK(restoredA->getParent(0) == restored.get());
    CHECK(restoredA->getChild(0)->getParent(0) == restoredA.get());
    CHECK(restoredA->getChild(0)->getParentCount() == 1);

    ENodePtr restoredA2 = restoredA->getChild(1);
    CHECK(restoredA2->getChildCount() == 1);
    CHECK(restoredA2->getChild(0)->getName() == "A2Leaf");
    CHECK(restoredA2->getChild(0)->getParent(0) == restoredA2.get());
    CHECK(restoredA2->getChild(0)->getParentCount() == 1);

    ENodePtr restoredB = restored->getChild(1);
    CHECK(restoredB->getChildCount() == 0);

    ENodePtr restoredC = restored->getChild(2);
    CHECK(restoredC->getChildCount() == 1);
    CHECK(restoredC->getChild(0)->getName() == "C1");
    CHECK(restoredC->getChild(0)->getParent(0) == restoredC.get());

    // 幂等: 恢复后再次序列化得到相同字节流。
    std::vector<uint8_t> dataAgain;
    CHECK(serializer->serialToData(restored.get(), dataAgain));
    CHECK(data == dataAgain);
}

void testSerializerSharedChild()
{
    ESerializer* serializer = ESerializer::instance();

    // 多父拓扑: shared 同时挂在 p1 与 p2 下, 节点表中只应出现一次。
    ENodePtr root(new ENode());
    root->setName("MultiRoot");
    ENodePtr p1(new ENode());
    p1->setName("P1");
    ENodePtr p2(new ENode());
    p2->setName("P2");
    ENodePtr shared(new ENode());
    shared->setName("Shared");
    ENodePtr leaf(new ENode());
    leaf->setName("Leaf");

    CHECK(root->addChild(p1));
    CHECK(root->addChild(p2));
    CHECK(p1->addChild(shared));
    CHECK(shared->addChild(leaf));
    CHECK(p2->addChild(shared));

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(root.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    CHECK(restored->getChildCount() == 2);
    ENodePtr restoredP1 = restored->getChild(0);
    ENodePtr restoredP2 = restored->getChild(1);
    CHECK(restoredP1->getName() == "P1");
    CHECK(restoredP2->getName() == "P2");
    CHECK(restoredP1->getChildCount() == 1);
    CHECK(restoredP2->getChildCount() == 1);

    ENodePtr sharedViaP1 = restoredP1->getChild(0);
    ENodePtr sharedViaP2 = restoredP2->getChild(0);
    CHECK(sharedViaP1.get() != nullptr);
    CHECK(sharedViaP1.get() == sharedViaP2.get()); // 共享子节点只重建一次
    CHECK(sharedViaP1->getName() == "Shared");
    CHECK(sharedViaP1->getId() == shared->getId());
    CHECK(sharedViaP1->getParentCount() == 2);
    CHECK(sharedViaP1->getParentIndex(restoredP1) == 0);
    CHECK(sharedViaP1->getParentIndex(restoredP2) == 1);

    CHECK(sharedViaP1->getChildCount() == 1);
    ENodePtr restoredLeaf = sharedViaP1->getChild(0);
    CHECK(restoredLeaf.get() != nullptr);
    CHECK(restoredLeaf->getName() == "Leaf");
    CHECK(restoredLeaf->getId() == leaf->getId());
    CHECK(restoredLeaf->getParentCount() == 1);
    CHECK(restoredLeaf->getParent(0) == sharedViaP1.get());
}

void testSerializerAllPropertyTypes()
{
    registerSerializerTestType();
    ESerializer* serializer = ESerializer::instance();

    ESmartPtr<SerializerTestNode> src(new SerializerTestNode());
    src->setName("PropsNode");
    src->m_int = -12345;
    src->m_long = 123456789L;
    src->m_double = 3.25;
    src->m_bool = true;
    src->m_string = "hello serializer";
    src->m_vec2 = EVec2(1.5, -2.25);
    src->m_vec3 = EVec3(1.0, -2.0, 3.5);
    src->m_vec4 = EVec4(4.0, -5.0, 6.5, 7.25);
    src->m_color = EColor(0.25, 0.5, 0.75, 1.0);
    src->m_matrix.makeRotate(0.5, 0.0, 0.0, 1.0);
    src->m_matrix.setTranslate(1.5, -2.5, 3.5);
    src->m_intList = { 1, -2, 300 };
    src->m_doubleList = { 0.5, -1.25, 2.75 };
    src->m_stringList = { "alpha", "", "gamma" };
    src->m_boolList = { true, false, true };
    src->m_variant = EVariant(2026);
    src->m_emptyVariant = EVariant();
    src->m_nodePtr = ENodePtr(new ENode()); // 运行时指针属性: 应被跳过
    src->m_raw = static_cast<intptr_t>(0x1234); // 运行时指针属性: 应被跳过
    CHECK(src->m_nodePtr.get() != nullptr);

    // 混入一个默认 ENode 子节点: 验证按类名分别重建。
    ENodePtr child(new ENode());
    child->setName("PlainChild");
    CHECK(src->addChild(child));

    // ENodeRef 指向树内子节点: 反序列化后应按 id 解析回目标指针。
    src->m_nodeRef = ENodeRef(child.get());
    src->m_fileInfo = EFileInfo("D:/tmp/serializer_test_updated.txt");

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(src.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    CHECK(restored->getId() == src->getId());
    CHECK(restored->getName() == "PropsNode");
    CHECK(restored->getOrCreatMeta()->getClassName() == "SerializerTestNode");
    CHECK(restored->getChildCount() == 1);
    CHECK(restored->getChild(0).get() != nullptr);
    CHECK(restored->getChild(0)->getOrCreatMeta()->getClassName() == "ENode");
    CHECK(restored->getChild(0)->getName() == "PlainChild");
    CHECK(restored->getChild(0)->getParent(0) == restored.get());

    SerializerTestNode* dst = dynamic_cast<SerializerTestNode*>(restored.get());
    CHECK(dst != nullptr);
    if (dst == nullptr)
    {
        return;
    }

    CHECK(dst->m_int == src->m_int);
    CHECK(dst->m_long == src->m_long);
    CHECK(dst->m_double == src->m_double);
    CHECK(dst->m_bool == src->m_bool);
    CHECK(dst->m_string == src->m_string);
    CHECK(dst->m_vec2.x == src->m_vec2.x);
    CHECK(dst->m_vec2.y == src->m_vec2.y);
    CHECK(dst->m_vec3.x == src->m_vec3.x);
    CHECK(dst->m_vec3.y == src->m_vec3.y);
    CHECK(dst->m_vec3.z == src->m_vec3.z);
    CHECK(dst->m_vec4.x == src->m_vec4.x);
    CHECK(dst->m_vec4.y == src->m_vec4.y);
    CHECK(dst->m_vec4.z == src->m_vec4.z);
    CHECK(dst->m_vec4.w == src->m_vec4.w);
    CHECK(dst->m_color.r == src->m_color.r);
    CHECK(dst->m_color.g == src->m_color.g);
    CHECK(dst->m_color.b == src->m_color.b);
    CHECK(dst->m_color.a == src->m_color.a);
    bool matrixEqual = true;
    for (int i = 0; i < 16; ++i)
    {
        if (dst->m_matrix.dataVec[i] != src->m_matrix.dataVec[i])
        {
            matrixEqual = false;
        }
    }
    CHECK(matrixEqual);
    CHECK(dst->m_intList == src->m_intList);
    CHECK(dst->m_doubleList == src->m_doubleList);
    CHECK(dst->m_stringList == src->m_stringList);
    CHECK(dst->m_boolList == src->m_boolList);
    CHECK(dst->m_variant.m_type == EVariant::INT);
    CHECK(dst->m_variant.to_int() == 2026);
    CHECK(dst->m_emptyVariant.m_type == EVariant::EMPTY);
    CHECK(dst->m_fileInfo.getFilePath()
          == "D:/tmp/serializer_test_updated.txt");
    CHECK(dst->m_nodeRef.getId() == child->getId());
    CHECK(dst->m_nodeRef.getTypeName() == "ENode");
    CHECK(dst->m_nodeRef.isResolved());
    CHECK(dst->m_nodeRef.getNode() == restored->getChild(0).get());

    // 运行时指针属性不参与序列化: 目标节点恢复为默认值。
    CHECK(dst->m_nodePtr.get() == nullptr);
    CHECK(dst->m_raw == 0);

    // 恢复后的属性缓存值与写入值一致。
    ENodeMetaPtr dstMeta = restored->getOrCreatMeta();
    ENodeMetaPropertyPtr intProp = dstMeta->getProperty("ui_int");
    CHECK(intProp != nullptr);
    if (intProp != nullptr)
    {
        CHECK(intProp->value.m_type == EVariant::INT);
        CHECK(intProp->value.to_int() == -12345);
    }
    ENodeMetaPropertyPtr variantProp = dstMeta->getProperty("ui_variant");
    CHECK(variantProp != nullptr);
    if (variantProp != nullptr)
    {
        CHECK(variantProp->value.m_type == EVariant::INT);
        CHECK(variantProp->value.to_int() == 2026);
    }
    ENodeMetaPropertyPtr nodePtrProp = dstMeta->getProperty("ui_nodePtr");
    CHECK(nodePtrProp != nullptr);
    if (nodePtrProp != nullptr)
    {
        CHECK(nodePtrProp->value.m_type == EVariant::NODE_PTR);
        CHECK(nodePtrProp->value.to_ENode() == nullptr);
    }
    ENodeMetaPropertyPtr fileInfoProp = dstMeta->getProperty("ui_fileInfo");
    CHECK(fileInfoProp != nullptr);
    if (fileInfoProp != nullptr)
    {
        CHECK(fileInfoProp->value.m_type == EVariant::FILEINFO);
        CHECK(fileInfoProp->value.to_EFileInfo().getFilePath()
              == "D:/tmp/serializer_test_updated.txt");
    }
    ENodeMetaPropertyPtr nodeRefProp = dstMeta->getProperty("ui_nodeRef");
    CHECK(nodeRefProp != nullptr);
    if (nodeRefProp != nullptr)
    {
        CHECK(nodeRefProp->value.m_type == EVariant::NODE_REF);
        ENodeRef ref = nodeRefProp->value.to_ENodeRef();
        CHECK(ref.getId() == child->getId());
        CHECK(ref.getTypeName() == "ENode");
        CHECK(ref.isResolved());
        CHECK(ref.getNode() == restored->getChild(0).get());
    }

    // 幂等: 恢复后再次序列化得到相同字节流(跳过属性仍不落盘)。
    std::vector<uint8_t> dataAgain;
    CHECK(serializer->serialToData(restored.get(), dataAgain));
    CHECK(data == dataAgain);
}

void testSerializerENodeDemoRoundTrip()
{
    // 依赖 tests_main 中先执行的 testPluginLoader(): 已加载 PluginTemplate 并注册 ENodeDemo 类型。
    ESerializer* serializer = ESerializer::instance();
    EManager* manager = EManager::instance();

    ENodePtr demo = manager->newNode("ENodeDemo");
    CHECK(demo != nullptr);
    if (demo == nullptr)
    {
        return;
    }

    // 给 Variant 属性写入一个非空值, 验证其类型与载荷都能往返。
    ENodeMetaPtr srcMeta = demo->getOrCreatMeta();
    ENodeMetaPropertyPtr srcVariantProp = srcMeta->getProperty("ui_testVariant");
    CHECK(srcVariantProp != nullptr);
    if (srcVariantProp != nullptr)
    {
        srcVariantProp->setPropertyValue(EVariant(EString("demo variant")));
    }

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(demo.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    CHECK(restored->getId() == demo->getId());
    CHECK(restored->getName() == demo->getName());
    ENodeMetaPtr meta = restored->getOrCreatMeta();
    CHECK(meta->getClassName() == "ENodeDemo");

    const auto readProp = [&meta](const EString& name, EVariant& out) -> bool
    {
        ENodeMetaPropertyPtr prop = meta->getProperty(name);
        if (prop == nullptr)
        {
            return false;
        }
        prop->getPropertyValue(out);
        return true;
    };

    EVariant value;
    CHECK(readProp("ui_testInt", value));
    CHECK(value.m_type == EVariant::INT);
    CHECK(value.to_int() == 5);

    CHECK(readProp("ui_testString", value));
    CHECK(value.m_type == EVariant::STRING);
    CHECK(value.to_EString() == "ENodeDemo");

    CHECK(readProp("ui_testMode", value));
    CHECK(value.m_type == EVariant::INT);
    CHECK(value.to_int() == 0);

    CHECK(readProp("ui_testIntList", value));
    CHECK(value.m_type == EVariant::INT_LIST);
    CHECK(value.to_EIntList().size() == static_cast<size_t>(3));
    CHECK(value.to_EIntList()[0] == 1);
    CHECK(value.to_EIntList()[2] == 3);

    // 空 ENodeRef(id=0) 往返后仍保留目标类型约束。
    CHECK(readProp("ui_testNodeRef", value));
    CHECK(value.m_type == EVariant::NODE_REF);
    CHECK(value.to_ENodeRef().getId() == 0);
    CHECK(value.to_ENodeRef().getTypeName() == "ENode");
    CHECK(readProp("ui_testDemoRef", value));
    CHECK(value.m_type == EVariant::NODE_REF);
    CHECK(value.to_ENodeRef().getId() == 0);
    CHECK(value.to_ENodeRef().getTypeName() == "ENodeDemo");

    CHECK(readProp("ui_testFileInfo", value));
    CHECK(value.m_type == EVariant::FILEINFO);
    CHECK(value.to_EFileInfo().getFilePath() == "D:/tmp/ENodeDemoFile.txt");

    CHECK(readProp("ui_testVariant", value));
    CHECK(value.m_type == EVariant::STRING);
    CHECK(value.to_EString() == "demo variant");

    // ENodePtr 属性不参与序列化(仍为构造时的默认指针形态)。
    CHECK(readProp("ui_testNodePtr", value));
    CHECK(value.m_type == EVariant::NODE_PTR);

    // 幂等: 恢复后再次序列化得到相同字节流。
    std::vector<uint8_t> dataAgain;
    CHECK(serializer->serialToData(restored.get(), dataAgain));
    CHECK(data == dataAgain);
}

void testSerializerExtraPropertyForwardCompat()
{
    registerSerializerTestType();
    ESerializer* serializer = ESerializer::instance();

    // 源 meta 追加一个当前目标类 meta 中不存在的属性(模拟前向扩展数据)。
    ESmartPtr<SerializerTestNode> src(new SerializerTestNode());
    src->setName("ExtraPropSource");
    src->m_int = 77;
    src->getOrCreatMeta()->addProperty("ui_extraUnknown",
                                       EVariant(EString("forward")));

    std::vector<uint8_t> data;
    CHECK(serializer->serialToData(src.get(), data));

    ENodePtr restored = serializer->unserialFromData(data);
    CHECK(restored != nullptr);
    if (restored == nullptr)
    {
        return;
    }

    SerializerTestNode* dst = dynamic_cast<SerializerTestNode*>(restored.get());
    CHECK(dst != nullptr);
    if (dst != nullptr)
    {
        CHECK(dst->m_int == 77);
    }

    // 多出的属性按值类型注册到目标 meta。
    ENodeMetaPtr meta = restored->getOrCreatMeta();
    ENodeMetaPropertyPtr extraProp = meta->getProperty("ui_extraUnknown");
    CHECK(extraProp != nullptr);
    if (extraProp != nullptr)
    {
        CHECK(extraProp->typeName == "EString");
        CHECK(extraProp->value.m_type == EVariant::STRING);
        CHECK(extraProp->value.to_EString() == "forward");
    }
}

} // namespace

void testSerializer()
{
    testSerializerInstanceAndNullRoot();
    testSerializerMalformedData();
    testSerializerSingleNode();
    testSerializerTreeTopology();
    testSerializerSharedChild();
    testSerializerAllPropertyTypes();
    testSerializerENodeDemoRoundTrip();
    testSerializerExtraPropertyForwardCompat();
}
