#ifndef E_MODEL_H
#define E_MODEL_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Node/ENode.h>

/**模型类: 持有对象树根并负责模型级索引。*/
class COMMON_DLL EModel : public Referenced
{
public:
    EModel();
    virtual ~EModel();

    /**获取对象树根。*/
    ENodePtr getRoot();

    /**设置对象树根(反序列化/加载文档时替换整棵树):
     *  旧树与选择集被清空, 新根及全部后代递归绑定到本 model。空指针忽略。*/
    void setRoot(const ENodePtr& root);

    /**按 ID 在对象树中查找节点。*/
    ENodePtr getNodeById(int id);

    /**将 node 及其所有后代的 model 指针递归设置为 this;
     *  若 parent 非空且属于当前模型(node 挂在模型内父节点下), 同时记录 ECmdAddNode 命令供 undo。*/
    void OnAddChild(ENode* parent, ENode* node);

    /**更新当前被选中的对象集合。*/
    void OnSelectionChanged(const std::vector<ENodePtr>& selectedNodes);
    /**删除当前选中对象及其子项(暂未实现)。*/
    void OnDeleteSelectionWithSubNodes();
    /**删除当前选中对象自身(子项提升到父节点原位置)。*/
    void OnDeleteSelection();
    /**修改当前选中对象的父节点。*/
    void OnChangeParentOfSelectin(const ENodePtr& newParent);
    /**获取当前被选中的对象集合。*/
    const std::vector<ENodePtr>& getSelectedNodes() const;
    /**获取最后一个被选中的对象；没有选中项时返回 nullptr。*/
    ENodePtr getLastSelection() const;

protected:
    /**递归清空 node 及其所有后代的模型指针。*/
    void clearModelRecursive(ENode* node);
    /**递归设置 node 及其所有后代的 model 指针(不记录命令)。*/
    void bindModelRecursive(ENode* node);

private:
    ENodePtr m_root;
    std::vector<ENodePtr> m_selectedNodes;
};

/**EModel 的引用计数智能指针。*/
typedef ESmartPtr<EModel> EModelPtr;

#endif // E_MODEL_H
