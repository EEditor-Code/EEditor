#ifndef E_UI_TREE_H
#define E_UI_TREE_H

#include "EUIBase.h"
#include <DefineLibCommon.h>
#include <Node/EModel.h>

/**
 * @brief Tree UI element
 *
 * EUITree inherits from EUIBase and provides tree panel functionality.
 * First stage is a lightweight base; model binding and selection sync will
 * be ported from EEditor2 later.
 */
class COMMON_DLL EUITree : public EUIBase
{
public:
    EUITree();
    virtual ~EUITree();

    virtual EString getType();

    /**绑定对象树模型。*/
    virtual void setModel(const EModelPtr& model);
    /**获取当前绑定的对象树模型。*/
    const EModelPtr& getModel() const;

protected:
    EModelPtr m_model;
};

typedef ESmartPtr<EUITree> EUITreePtr;
typedef std::vector<EUITreePtr> EUITreeList;

#endif // E_UI_TREE_H
