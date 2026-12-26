#ifndef E_DOCUMENT_H
#define E_DOCUMENT_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Node/EModel.h>

/**文档对象: 一个文档可对应多个模型，当前先持有对象树模型。*/
class COMMON_DLL EDocument : public Referenced
{
public:
    EDocument();
    virtual ~EDocument();

    /**获取文档的对象树模型。*/
    EModelPtr getTreeModel() const;
    /**设置文档的对象树模型。*/
    void setTreeModel(const EModelPtr& model);

private:
    EModelPtr m_treeModel;
};

/**EDocument 的引用计数智能指针。*/
typedef ESmartPtr<EDocument> EDocumentPtr;

#endif // E_DOCUMENT_H
