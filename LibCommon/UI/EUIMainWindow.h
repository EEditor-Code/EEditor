#ifndef E_UI_MAIN_WINDOW_H
#define E_UI_MAIN_WINDOW_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

/**
 * @brief Main Window UI element
 * 
 * EUIMainWindow inherits from EUIBase and provides main window functionality.
 */
class COMMON_DLL EUIMainWindow : public EUIBase
{
public:
    EUIMainWindow();
    virtual ~EUIMainWindow();
};

typedef ESmartPtr<EUIMainWindow> EUIMainWindowPtr;
typedef std::vector<EUIMainWindowPtr> EUIMainWindowList;

#endif // E_UI_MAIN_WINDOW_H