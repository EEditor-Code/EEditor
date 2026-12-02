#ifndef E_MODEL_H
#define E_MODEL_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Item/EItem.h>

/**模型类: 持有对象树根并负责模型级索引。*/
class COMMON_DLL EModel : public Referenced
{
public:
    EModel();
    virtual ~EModel();

    /**获取对象树根。*/
    EItemPtr getRoot();

    /**按 ID 在对象树中查找节点。*/
    EItemPtr getItemById(int id);

    /**将 item 及其所有后代的 model 指针递归设置为 this。*/
    void OnAddChild(EItem* item);

protected:
    /**递归清空 item 及其所有后代的模型指针。*/
    void clearModelRecursive(EItem* item);

private:
    EItemPtr m_root;
};

/**EModel 的引用计数智能指针。*/
typedef ESmartPtr<EModel> EModelPtr;

#endif // E_MODEL_H
