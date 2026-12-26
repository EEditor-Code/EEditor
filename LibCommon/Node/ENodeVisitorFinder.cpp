#include "ENodeVisitorFinder.h"

bool ENodeVisitorFinder::handleENode(ENodePtr item, int depth, ENodePtr parentNode)
{
    (void)depth;
    (void)parentNode;

    if (targetId >= 0 && item->getId() == targetId)
    {
        targetNode = item;
        return false;
    }

    if (targetTag != 0 && item->getId() == targetTag)
    {
        targetNode = item;
        return false;
    }

    if (!targetName.empty() && item->getName() == targetName)
    {
        targetNode = item;
        return false;
    }

    if (targetName.empty() && targetTag == 0
        && item->getOrCreatMeta()->getClassName() == targetTypeName)
    {
        targetNode = item;
        return false;
    }
    return true;
}
