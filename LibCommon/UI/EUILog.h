#ifndef E_UI_LOG_H
#define E_UI_LOG_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

/**
 * @brief Log UI element
 *
 * EUILog inherits from EUIBase and provides log panel functionality.
 */
class COMMON_DLL EUILog : public EUIBase
{
public:
    EUILog();
    virtual ~EUILog();

    virtual EString getType();

    virtual void setDockWidget(void* dock);
    virtual void* getDockWidget();
    virtual void setVisible(bool visible);

protected:
    void* m_dockWidget = nullptr;
};

typedef ESmartPtr<EUILog> EUILogPtr;
typedef std::vector<EUILogPtr> EUILogList;

#endif // E_UI_LOG_H
