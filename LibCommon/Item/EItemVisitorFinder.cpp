#include "EItemVisitorFinder.h"

bool EItemVisitorFinder::handleEItem(EItemPtr item, int depth, EItemPtr parentItem)
{
    (void)depth;
    (void)parentItem;

    if (targetId >= 0 && item->getId() == targetId)
    {
        targetItem = item;
        return false;
    }

    if (targetTag != 0 && item->getId() == targetTag)
    {
        targetItem = item;
        return false;
    }

    if (!targetName.empty() && item->getName() == targetName)
    {
        targetItem = item;
        return false;
    }

    if (targetName.empty() && targetTag == 0
        && item->getOrCreatMeta()->getClassName() == targetTypeName)
    {
        targetItem = item;
        return false;
    }
    return true;
}
