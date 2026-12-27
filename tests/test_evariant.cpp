#include "test_evariant.h"
#include "test_check.h"

#include <FileInfo/EFileInfo.h>
#include <Node/ENode.h>
#include <Variant/EVariant.h>

namespace
{

/**测试用派生节点类型(验证派生 ENodePtr 向 ESmartPtr<ENode> 的转换)。*/
class EVariantTestNode : public ENode
{
public:
    EVariantTestNode()
    {
        m_type = "EVariantTestNode";
    }
};
typedef ESmartPtr<EVariantTestNode> EVariantTestNodePtr;

} // namespace

void testEVariant()
{
    // 1. ENodePtr 构造: 映射为 NODE_PTR, 存裸地址, 不持有强引用(引用计数不变)。
    ENodePtr node(new ENode());
    CHECK(node->getRefCount() == 1);

    {
        EVariant v(node);
        CHECK(v.m_type == EVariant::NODE_PTR);
        CHECK(v.to_ENode() == node.get());
        CHECK(v.to_intptr_t() == reinterpret_cast<intptr_t>(node.get()));
        CHECK(node->getRefCount() == 1); // EVariant 非拥有

        // to_ENodePtr(): 由裸指针构造强引用 → 引用计数 +1, 离开作用域后恢复。
        {
            ENodePtr strong = v.to_ENodePtr();
            CHECK(strong.get() == node.get());
            CHECK(node->getRefCount() == 2);
        }
        CHECK(node->getRefCount() == 1);
    }
    // EVariant 析构不得释放/减少 node 的引用。
    CHECK(node->getRefCount() == 1);
    CHECK(node->getId() > 0);

    // 2. 赋值: 从空/其它类型切到 NODE_PTR。
    EVariant v2;
    CHECK(v2.m_type == EVariant::EMPTY);
    CHECK(v2.to_ENode() == nullptr);
    CHECK(!v2.to_ENodePtr());

    v2 = node;
    CHECK(v2.m_type == EVariant::NODE_PTR);
    CHECK(v2.to_ENode() == node.get());
    CHECK(node->getRefCount() == 1);

    EVariant v3(42);
    v3 = node;
    CHECK(v3.m_type == EVariant::NODE_PTR);
    CHECK(v3.to_ENode() == node.get());

    // 3. 拷贝构造 / 拷贝赋值: 复制裸地址, 引用计数不变。
    EVariant vCopy(v2);
    CHECK(vCopy.m_type == EVariant::NODE_PTR);
    CHECK(vCopy.to_ENode() == node.get());
    CHECK(node->getRefCount() == 1);

    EVariant vAssigned;
    vAssigned = v2;
    CHECK(vAssigned.m_type == EVariant::NODE_PTR);
    CHECK(vAssigned.to_ENode() == node.get());
    CHECK(node->getRefCount() == 1);

    // 4. 空 ENodePtr: 仍为 NODE_PTR 且指针为空; to_ENodePtr 返回空指针。
    ENodePtr empty;
    EVariant vEmpty(empty);
    CHECK(vEmpty.m_type == EVariant::NODE_PTR);
    CHECK(vEmpty.to_ENode() == nullptr);
    CHECK(!vEmpty.to_ENodePtr());

    // 5. 派生 ENodePtr: 隐式转换到 ESmartPtr<ENode> 通道。
    EVariantTestNodePtr derived(new EVariantTestNode());
    CHECK(derived->getRefCount() == 1);
    EVariant vDerived(derived);
    CHECK(vDerived.m_type == EVariant::NODE_PTR);
    CHECK(vDerived.to_ENode() == derived.get());
    CHECK(derived->getRefCount() == 1);
    vAssigned = derived;
    CHECK(vAssigned.m_type == EVariant::NODE_PTR);
    CHECK(vAssigned.to_ENode() == derived.get());
    CHECK(derived->getRefCount() == 1);

    // 6. clear / 重赋其它类型后不再是 NODE_PTR。
    v2.clear();
    CHECK(v2.m_type == EVariant::EMPTY);
    CHECK(v2.to_ENode() == nullptr);
    CHECK(node->getRefCount() == 1);

    v3 = 7;
    CHECK(v3.m_type == EVariant::INT);
    CHECK(v3.to_ENode() == nullptr);
    CHECK(!v3.to_ENodePtr());

    // 7. EFileInfo(FILEINFO): 仿 ENodeRef, 堆上拷贝一份 EFileInfo(按路径重建);
    //    构造/赋值/拷贝各自持有独立副本, clear/析构释放; 路径可取回。
    {
        EFileInfo file("D:/tmp/fileinfo_variant_test.txt");
        {
            EVariant fv(file);
            CHECK(fv.m_type == EVariant::FILEINFO);
            CHECK(fv.to_EFileInfo().getFilePath()
                  == "D:/tmp/fileinfo_variant_test.txt");
            CHECK(&fv.to_EFileInfo() != &file); // 堆上独立副本

            EVariant fcopy(fv);
            CHECK(fcopy.m_type == EVariant::FILEINFO);
            CHECK(fcopy.to_EFileInfo().getFilePath()
                  == "D:/tmp/fileinfo_variant_test.txt");
            CHECK(&fcopy.to_EFileInfo() != &fv.to_EFileInfo());

            EVariant fassigned(17);
            fassigned = file;
            CHECK(fassigned.m_type == EVariant::FILEINFO);
            CHECK(fassigned.to_EFileInfo().getFilePath()
                  == "D:/tmp/fileinfo_variant_test.txt");

            EVariant f2(file);
            EFileInfo other("D:/tmp/other_file.txt");
            f2 = other; // 同类型赋值: 释放旧副本, 按新路径重建
            CHECK(f2.to_EFileInfo().getFilePath() == "D:/tmp/other_file.txt");
            f2 = f2.to_EFileInfo(); // 自赋值保护
            CHECK(f2.to_EFileInfo().getFilePath() == "D:/tmp/other_file.txt");

            CHECK(fv.getStrForDebug().find("FileInfo") != EString::npos);
            CHECK(fv.getStrForDebug().find("D:/tmp/fileinfo_variant_test.txt")
                  != EString::npos);
            CHECK(fv.getStrForDisplay() == "D:/tmp/fileinfo_variant_test.txt");
        }

        EVariant fclear(file);
        fclear.clear();
        CHECK(fclear.m_type == EVariant::EMPTY);
    }
}
