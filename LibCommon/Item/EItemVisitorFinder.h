#ifndef E_ITEM_VISITOR_FINDER_H
#define E_ITEM_VISITOR_FINDER_H

#include <Item/EItemVisitor.h>

/**按标签、名称、类型名或 ID 查找单个 EItem 的访问器。*/
class EItemVisitorFinder : public EItemVisitor
{
public:
    long targetTag = 0;
    EString targetName;
    EItemPtr targetItem;
    EString targetTypeName;
    int targetId = -1;

    bool handleEItem(EItemPtr item, int depth, EItemPtr parentItem) override;
};

#endif // E_ITEM_VISITOR_FINDER_H
