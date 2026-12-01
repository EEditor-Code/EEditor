#ifndef E_ITEM_VISITOR_H
#define E_ITEM_VISITOR_H

#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Item/EItem.h>
#include <SmartPtr/ESmartPtr.h>

#include <cstddef>
#include <deque>

/**EItem 访问器：深度优先遍历整棵子项树。*/
class EItemVisitor;
typedef ESmartPtr<EItemVisitor> EItemVisitorPtr;
class COMMON_DLL EItemVisitor : public Referenced
{
public:
    EItemVisitor();
    virtual ~EItemVisitor();

    /**深度优先遍历 item 及其所有子项。*/
    virtual void travelEItem(EItemPtr item, int depth = 0);

    /**遍历回调: 返回 true 继续遍历子项, false 停止当前分支。*/
    virtual bool handleEItem(EItemPtr item, int depth, EItemPtr parentItem);

    /**设置访问器名称(供调试/日志)。*/
    void setName(const EString& name);
    /**获取访问器名称。*/
    EString getName();

protected:
    std::deque<EItemPtr> m_stackItem; ///< 遍历栈(保存当前父项)
    EString m_name;                   ///< 访问器名称
};

#endif // EITEM_VISITOR_H
