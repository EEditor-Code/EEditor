#ifndef E_UI_MENU_H
#define E_UI_MENU_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

/**
 * @brief Menu UI element
 * 
 * EUIMenu inherits from EUIBase and provides menu functionality.
 * Can contain menu items as children.
 */
class COMMON_DLL EUIMenu : public EUIBase
{
public:
    EUIMenu();
    virtual ~EUIMenu();

    /**
     * @brief Get the type name of this class
     */
    virtual EString getType();

protected:
};

typedef ESmartPtr<EUIMenu> EUIMenuPtr;
typedef std::vector<EUIMenuPtr> EUIMenuList;

#endif // E_UI_MENU_H
