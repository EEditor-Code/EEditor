#include "EUIVisitorTick.h"

EUIVisitorTick::EUIVisitorTick() = default;

EUIVisitorTick::~EUIVisitorTick() = default;

void EUIVisitorTick::travelENode(ENodePtr item, int depth)
{
    if (item == nullptr)
    {
        return;
    }

    EUIBase* ui = dynamic_cast<EUIBase*>(item.get());
    if (ui != nullptr)
    {
        ui->tickBegin();
        ui->tick();
    }

    for (size_t i = 0; i < item->getChildCount(); ++i)
    {
        travelENode(item->getChild(static_cast<int>(i)), depth + 1);
    }

    if (ui != nullptr)
    {
        ui->tickEnd();
    }
}
