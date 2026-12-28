#ifndef E_DOCUMENT_H
#define E_DOCUMENT_H

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Node/EModel.h>
#include <Variant/EString.h>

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

    /**保存文档对象树到文件: 经 ESerializer::serialToData 序列化当前模型根,
     *  二进制写入 filePath; 成功返回 true。*/
    bool saveToFile(const EString& filePath);
    /**从文件读取文档对象树: 读取 filePath 二进制数据经 ESerializer::unserialFromData
     *  重建; 成功后替换当前模型的根, 失败时文档保持不变。*/
    bool readFromFile(const EString& filePath);

private:
    EModelPtr m_treeModel;
};

/**EDocument 的引用计数智能指针。*/
typedef ESmartPtr<EDocument> EDocumentPtr;

#endif // E_DOCUMENT_H
