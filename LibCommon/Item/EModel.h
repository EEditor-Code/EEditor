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

    /**更新当前被选中的对象集合。*/
    void OnSelectionChanged(const std::vector<EItemPtr>& selectedItems);
    /**删除当前选中对象及其子项(暂未实现)。*/
    void OnDeleteSelectionWithSubItem();
    /**删除当前选中对象自身(子项提升到父节点原位置)。*/
    void OnDeleteSelection();
    /**修改当前选中对象的父节点。*/
    void OnChangeParentOfSelectin(const EItemPtr& newParent);
    /**获取当前被选中的对象集合。*/
    const std::vector<EItemPtr>& getSelectedItems() const;
    /**获取最后一个被选中的对象；没有选中项时返回 nullptr。*/
    EItemPtr getLastSelection() const;

protected:
    /**递归清空 item 及其所有后代的模型指针。*/
    void clearModelRecursive(EItem* item);

private:
    EItemPtr m_root;
    std::vector<EItemPtr> m_selectedItems;
};

/**EModel 的引用计数智能指针。*/
typedef ESmartPtr<EModel> EModelPtr;

#endif // E_MODEL_H
