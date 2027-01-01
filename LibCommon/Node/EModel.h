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

    /**记录新增节点命令: 节点已通过 addChild 挂入本模型后调用, 构造 ECmdAddNode 并入栈。
     *  index < 0 时按当前父子关系取节点下标。仅供 ImGUITree::createAddNode 调用。*/
    void OnAddChild(const ENodePtr& parent, const ENodePtr& node, int index = -1);

    /**复制当前选中节点(供 ImGUITree 顶部 Copy 按钮与右键 Copy 菜单调用)。*/
    void OnCopyNode();
    /**复制当前选中节点及其整棵子树(供 ImGUITree Copy Sub Tree 菜单/按钮调用)。*/
    void OnCopyWithSubNodes();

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

private:
    ENodePtr m_root;
    std::vector<ENodePtr> m_selectedNodes;
};

/**EModel 的引用计数智能指针。*/
typedef ESmartPtr<EModel> EModelPtr;

#endif // E_MODEL_H
