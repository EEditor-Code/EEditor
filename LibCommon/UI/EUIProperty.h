#ifndef E_UI_PROPERTY_H
#define E_UI_PROPERTY_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

/**
 * @brief Property UI element
 *
 * EUIProperty inherits from EUIBase and provides property panel functionality.
 * First stage is a lightweight base; model binding and selection sync will
 * be ported from EEditor2 later.
 */
class COMMON_DLL EUIProperty : public EUIBase
{
public:
    EUIProperty();
    virtual ~EUIProperty();

    virtual EString getType();

protected:
};

typedef ESmartPtr<EUIProperty> EUIPropertyPtr;
typedef std::vector<EUIPropertyPtr> EUIPropertyList;

#endif // E_UI_PROPERTY_H
