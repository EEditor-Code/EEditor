#ifndef E_NODE_VISITOR_H
#define E_NODE_VISITOR_H

#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Node/ENode.h>
#include <SmartPtr/ESmartPtr.h>

#include <cstddef>
#include <deque>

/**ENode 访问器：深度优先遍历整棵子项树。*/
class ENodeVisitor;
typedef ESmartPtr<ENodeVisitor> ENodeVisitorPtr;
class COMMON_DLL ENodeVisitor : public Referenced
{
public:
    ENodeVisitor();
    virtual ~ENodeVisitor();

    /**深度优先遍历 item 及其所有子项。*/
    virtual void travelENode(ENodePtr item, int depth = 0);

    /**遍历回调: 返回 true 继续遍历子项, false 停止当前分支。*/
    virtual bool handleENode(ENodePtr item, int depth, ENodePtr parentNode);

    /**设置访问器名称(供调试/日志)。*/
    void setName(const EString& name);
    /**获取访问器名称。*/
    EString getName();

protected:
    std::deque<ENodePtr> m_stackNode; ///< 遍历栈(保存当前父项)
    EString m_name;                   ///< 访问器名称
};

#endif // ENODE_VISITOR_H
