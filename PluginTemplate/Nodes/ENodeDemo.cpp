#include "ENodeDemo.h"

#if EE_REFLECTION_HAS_AUTOGEN(ENodeDemo)
#include <ENodeDemo_autogen.hpp>
#endif

struct ENodeDemoData
{
    // 预留: 本类暂无内部运行状态(演示类)
};

ENodeDemo::ENodeDemo()
{
    this->setName("ENodeDemo");
    this->m_type = "ENodeDemo";
    this->m_data = new ENodeDemoData;

    // 节点指针初始值: 指向一个新建的 ENode(由 ENodePtr 强引用持有)
    ui_testNodePtr = new ENode();


    // 属性默认值(简单类型已在头文件内联; 此处补列表/引用/泛型值的初值)
    ui_testIntList = { 1, 2, 3 };
    ui_testDoubleList = { 1.1, 2.2, 3.3 };
    ui_testStringList = { "alpha", "beta", "gamma" };
    ui_testBoolList = { true, false, true };
    ui_testNodeRef.setTypeName("ENode");        // 通用对象引用: 目标类型为 ENode 基类
    ui_testDemoRef.setTypeName("ENodeDemo");    // 类型化引用: 目标类型为 ENodeDemo
    ui_testVariant = EVariant(); // 空值(EMPTY); 面板可切换 string/int/double/bool
                                 //
#if EE_REFLECTION_HAS_AUTOGEN(ENodeDemo)
    ENodeDemo_construct_autogen(this);
#endif
}

ENodeDemo::~ENodeDemo()
{
    delete this->m_data;
    this->m_data = nullptr;
}

// TODO: open 版 LibCommon 尚无序列化接口；接入后恢复 packDataPre/unpackDataPre。

// ===== OnSet_ 回调: 演示占位 =====
// 属性面板改值经属性通道写入成员后调用; 需要副作用(重建/下发底层/联动)时在此实现
// (参考 E3DGeometryBox::OnSet_ui_size / E3DMatrixTransformVsg::OnSet_ui_matrix)
void ENodeDemo::OnSet_ui_testInt(const int& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testDouble(const double& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testBool(const bool& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testString(const EString& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testVec2(const EVec2& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testVec3(const EVec3& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testVec4(const EVec4& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testColor(const EColor& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testMatrix(const EMatrix4x4& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testMode(const EnumTemplateMode& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testIntList(const EIntList& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testDoubleList(const EDoubleList& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testStringList(const EStringList& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testBoolList(const EBoolList& value)
{
    (void)value;
}

void ENodeDemo::OnSet_ui_testVariant(const EVariant& value)
{
    (void)value;
}

void ENodeDemo::ui_testFunc()
{
}

int ENodeDemo::ui_testAdd(int a, int b)
{
    return a + b;
}
