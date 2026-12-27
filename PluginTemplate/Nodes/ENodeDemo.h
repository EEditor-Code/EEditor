#ifndef H_ENodeDemo
#define H_ENodeDemo


#include <FileInfo/EFileInfo.h>
#include <Node/ENode.h>
#include <Node/ENodeRef.h>
#include <Variant/EVariant.h>
#include <Variant/EVec2.h>
#include <Variant/EVec3.h>
#include <Variant/EVec4.h>
#include <Variant/EMatrix4x4.h>

struct ENodeDemoData;

/**属性类型全覆盖演示类: 声明了 EUIPropertyQt 属性面板支持的全部属性类型
 * (int/double/bool/EString/EVec2/3/4/EColor/EMatrix4x4/类内枚举/三种列表/
 *  对象引用 ENodeRef/泛型 EVariant),供新类属性定义参考。
 * 已知限制: ENodeRef 与 EVariant 暂不参与属性序列化。*/
class ENodeDemo;
typedef ESmartPtr<ENodeDemo> ENodeDemoPtr;
class ENodeDemo : public ENode
{
public:
    /**演示枚举(autogen 只识别【类内】枚举; 生成 typeName="int" + ifEnum + enumNames)*/
    enum EnumTemplateMode
    {
        ModeA,
        ModeB,
        ModeC
    };

    ENodeDemo();
    virtual ~ENodeDemo();

    // TODO: open 版 LibCommon 尚无序列化接口（ESerializeWriter/ESerializeReader），
    //       接入后恢复 packDataPre/unpackDataPre 的引用序列化示范。

    // ===== ui 属性: 覆盖 EUIPropertyQt 支持的全部类型 =====
    // 注释规范(2026-10-09): \brief 中文 + \~english 英文(见 PluginUIQt/readme §十八;
    // 属性面板 "?" 悬停显示, 按当前语言取段)
    /*!
        \brief 整型测试值。
        \~english Integer test value.
        \nameCN 测试整数
    */
    int ui_testInt = 5;
    void OnSet_ui_testInt(const int& value);
    /*!
        \brief 浮点测试值。
        \~english Double test value.
        \nameCN 测试浮点
    */
    double ui_testDouble = 9.9;
    void OnSet_ui_testDouble(const double& value);
    /*!
        \brief 布尔测试值。
        \~english Boolean test value.
        \nameCN 测试布尔
    */
    bool ui_testBool = true;
    void OnSet_ui_testBool(const bool& value);
    /*!
        \brief 字符串测试值(初始值 = 类名)。
        \~english String test value (initialized to the class name).
        \nameCN 测试字符串
    */
    EString ui_testString = "ENodeDemo";
    void OnSet_ui_testString(const EString& value);
    /*!
        \brief 二维向量测试值。
        \~english 2D vector test value.
        \nameCN 测试二维向量
    */
    EVec2 ui_testVec2 = EVec2(1.0, 2.0);
    void OnSet_ui_testVec2(const EVec2& value);
    /*!
        \brief 三维向量测试值。
        \~english 3D vector test value.
        \nameCN 测试三维向量
    */
    EVec3 ui_testVec3 = EVec3(1.0, 2.0, 3.0);
    void OnSet_ui_testVec3(const EVec3& value);
    /*!
        \brief 四维向量测试值。
        \~english 4D vector test value.
        \nameCN 测试四维向量
    */
    EVec4 ui_testVec4 = EVec4(1.0, 2.0, 3.0, 4.0);
    void OnSet_ui_testVec4(const EVec4& value);
    /*!
        \brief 颜色测试值(RGBA, 0~1 浮点)。
        \~english Color test value (RGBA floats, 0..1).
        \nameCN 测试颜色
    */
    EColor ui_testColor = EColor(1.0, 0.55, 0.1, 1.0);
    void OnSet_ui_testColor(const EColor& value);
    /*!
        \brief 4x4 矩阵测试值(默认单位阵, 无需赋初值)。
        \~english 4x4 matrix test value (identity by default).
        \nameCN 测试矩阵
    */
    EMatrix4x4 ui_testMatrix;
    void OnSet_ui_testMatrix(const EMatrix4x4& value);
    /*!
        \brief 枚举测试值(类内枚举 ⇒ 面板显示为下拉)。
        \~english Enum test value (class-scope enum, shown as a combo box).
        \nameCN 测试枚举
    */
    EnumTemplateMode ui_testMode = ModeA;
    void OnSet_ui_testMode(const EnumTemplateMode& value);
    /*!
        \brief 整型列表测试值。
        \~english Integer list test value.
        \nameCN 测试整型列表
    */
    EIntList ui_testIntList;
    void OnSet_ui_testIntList(const EIntList& value);
    /*!
        \brief 浮点列表测试值。
        \~english Double list test value.
        \nameCN 测试浮点列表
    */
    EDoubleList ui_testDoubleList;
    void OnSet_ui_testDoubleList(const EDoubleList& value);
    /*!
        \brief 字符串列表测试值。
        \~english String list test value.
        \nameCN 测试字符串列表
    */
    EStringList ui_testStringList;
    void OnSet_ui_testStringList(const EStringList& value);
    /*!
        \brief 布尔列表测试值。
        \~english Boolean list test value.
        \nameCN 测试布尔列表
    */
    EBoolList ui_testBoolList;
    void OnSet_ui_testBoolList(const EBoolList& value);
    /*!
        \brief 泛型值测试值(面板支持 string/int/double/bool/null 子编辑器)。
        \~english Variant test value (panel provides string/int/double/bool sub-editors).
        \nameCN 测试泛型值
    */
    EVariant ui_testVariant;
    void OnSet_ui_testVariant(const EVariant& value);
    /*!
        \brief 无参测试函数。
        \~english Parameterless test function.
        \nameCN 测试函数
    */
    void ui_testFunc();
    /*!
        \brief 带参数与返回值的测试函数(返回 a + b)。
        \~english Test function with parameters and return value (returns a + b).
        \nameCN 测试加法
    */
    int ui_testAdd(int a, int b);
    /*!
        \brief 对象引用测试值(ENodeRef, 非拥有引用; typeName 在构造中设为 ENode)。
        \~english Object reference test value (ENodeRef, non-owning reference;
        typeName is set to "ENode" in the constructor).
        \nameCN 测试对象引用
    */
    ENodeRef ui_testNodeRef;
    /*!
        \brief 类型化对象引用测试值(ENodeRef, 目标类型为 ENodeDemo)。
        \~english Typed object reference test value (ENodeRef targeting ENodeDemo).
        \nameCN 测试类引用
    */
    ENodeRef ui_testDemoRef;
    /*!
        \brief 智能指针对象引用测试值(ENodePtr, 反射按 ENodePtr 节点指针通道处理)。
        \~english Smart-pointer object reference test value (ENodePtr, handled by the
        ENodePtr node-pointer channel in reflection).
        \nameCN 测试节点指针引用
    */
    ENodePtr ui_testNodePtr;
    /*!
        \brief 文件信息测试值(EFileInfo, 默认路径初始化; EVariant 以 FILEINFO 副本存放)。
        \~english File info test value (EFileInfo, initialized with a default path;
        stored in EVariant as a FILEINFO copy).
        \nameCN 测试文件信息
    */
    EFileInfo ui_testFileInfo{ "D:/tmp/ENodeDemoFile.txt" };

protected:
    ENodeDemoData* m_data;
};


#endif //H_ENodeDemo
