#ifndef H_EUIVisitorTick
#define H_EUIVisitorTick

#include <Node/ENodeVisitor.h>
#include <UI/EUIBase.h>

class EUIVisitorTick;
typedef ESmartPtr<EUIVisitorTick> EUIVisitorTickPtr;

/**按先序进入、后序退出的顺序遍历 EUI 对象树并调用 tick 生命周期。*/
class EUIVisitorTick : public ENodeVisitor
{
public:
    EUIVisitorTick();
    virtual ~EUIVisitorTick();

    void travelENode(ENodePtr item, int depth = 0) override;
};

#endif // H_EUIVisitorTick
