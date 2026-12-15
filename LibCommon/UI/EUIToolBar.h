#ifndef E_UI_TOOLBAR_H
#define E_UI_TOOLBAR_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

class COMMON_DLL EUIToolBar : public EUIBase
{
public:
    EUIToolBar();
    virtual ~EUIToolBar();

    virtual EString getType();

protected:
};

typedef ESmartPtr<EUIToolBar> EUIToolBarPtr;
typedef std::vector<EUIToolBarPtr> EUIToolBarList;

#endif // E_UI_TOOLBAR_H
