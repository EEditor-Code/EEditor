#ifndef E_MANAGER_H
#define E_MANAGER_H

#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Delegate/delegate.h>
#include <Node/ENode.h>
#include <Document/EDocument.h>

#include <vector>

/**新文档创建事件代理：参数为刚创建的文档。*/
using EDelegateNewDocument = EDelegate<void(const EDocumentPtr&)>;

/**切换文档事件代理：参数为切换后的当前文档。*/
using EDelegateSwitchDocument = EDelegate<void(const EDocumentPtr&)>;

/**关闭文档事件代理：参数为被关闭的文档。*/
using EDelegateCloseDocument = EDelegate<void(const EDocumentPtr&)>;

/**ENode 类型管理器：用 ENode 对象表示类型，维护类型树与对象创建。*/
class COMMON_DLL EManager
{
public:
    static EManager* instance();

    void addToNodeTypeRoot(ENodePtr itemType);

    ENodePtr getTypeRoot();
    ENodePtr getSettingRoot();
    ENodePtr getUIRoot();

    /**创建新文档，加入文档列表并设为当前文档。*/
    EDocumentPtr newDocument();
    /**获取当前文档。*/
    EDocumentPtr getCurrentDocument() const;
    /**设置当前文档。*/
    void switchDocument(const EDocumentPtr& document);
    /**关闭文档：将文档对象从文档列表中剔除。*/
    void closeDocument(const EDocumentPtr& document);

    /**注册新文档创建事件回调，返回用于注销的句柄。*/
    int registDelegateNewDocument(const EDelegateNewDocument& delegate);
    /**注销新文档创建事件回调。*/
    void unregistDelegateNewDocument(int id);

    /**注册切换文档事件回调，返回用于注销的句柄。*/
    int registDelegateSwitchDocument(const EDelegateSwitchDocument& delegate);
    /**注销切换文档事件回调。*/
    void unregistDelegateSwitchDocument(int id);

    /**注册关闭文档事件回调，返回用于注销的句柄。*/
    int registDelegateCloseDocument(const EDelegateCloseDocument& delegate);
    /**注销关闭文档事件回调。*/
    void unregistDelegateCloseDocument(int id);

    /**按类型名创建对象（工厂函数由反射注册）。*/
    ENodePtr newNode(const EString& itemTypeName);
    /**按类型节点创建对象。*/
    ENodePtr newNode(ENodePtr typeNodePtr);

    /**类型 is-a 判定。*/
    bool isTypeOf(const EString& candidateType, const EString& baseType) const;

protected:
    ENodePtr m_typeRoot;
    ENodePtr m_settingRoot;
    ENodePtr m_uiRoot;
    std::vector<EDocumentPtr> m_documents;
    EDocumentPtr m_currentDocument;
    std::vector<EDelegateNewDocument> m_newDocumentDelegates;
    std::vector<EDelegateSwitchDocument> m_switchDocumentDelegates;
    std::vector<EDelegateCloseDocument> m_closeDocumentDelegates;

    EManager();
    virtual ~EManager();

    static EManager* m_instance;
};

#endif // E_MANAGER_H
