#ifndef E_UI_PROPERTY_H
#define E_UI_PROPERTY_H

#include "EUIBase.h"
#include <DefineLibCommon.h>
#include <Node/EModel.h>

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

    /**绑定对象树模型。*/
    virtual void setModel(const EModelPtr& model);
    /**获取当前绑定的对象树模型。*/
    const EModelPtr& getModel() const;

protected:
    EModelPtr m_model;
};

typedef ESmartPtr<EUIProperty> EUIPropertyPtr;
typedef std::vector<EUIPropertyPtr> EUIPropertyList;

#endif // E_UI_PROPERTY_H
