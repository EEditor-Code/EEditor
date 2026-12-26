#ifndef E_NODE_VISITOR_FINDER_H
#define E_NODE_VISITOR_FINDER_H

#include <Node/ENodeVisitor.h>

/**按标签、名称、类型名或 ID 查找单个 ENode 的访问器。*/
class ENodeVisitorFinder : public ENodeVisitor
{
public:
    long targetTag = 0;
    EString targetName;
    ENodePtr targetNode;
    EString targetTypeName;
    int targetId = -1;

    bool handleENode(ENodePtr item, int depth, ENodePtr parentNode) override;
};

#endif // E_NODE_VISITOR_FINDER_H
