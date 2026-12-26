#include "EManager.h"
#include <Node/ENodeVisitorFinder.h>
#include <Node/ENodeMetaFunction.h>
#include <Variant/EVariant.h>

#include <algorithm>
#include <cstdarg>
#include <functional>
#include <string>
#include <vector>

namespace
{

/**ENode 类型的工厂函数(对应自动生成代码中的 ENode_factoryFun)。*/
class ENodeFactoryFun : public ENodeMetaFunction
{
protected:
    void callInternal(intptr_t nodePtr, ...) override
    {
        va_list args;
        va_start(args, nodePtr);
        EVariant* valueReturn = va_arg(args, EVariant*);

        ENode* newNode = new ENode();
        *valueReturn = reinterpret_cast<intptr_t>(newNode);

        va_end(args);
    }
};

} // namespace

EManager* EManager::m_instance = nullptr;

EManager::EManager()
{
    m_typeRoot = new ENode();
    m_typeRoot->setName("TypeRoot");

    // 注册 ENode 基类类型节点(与 EEditor2 的 ENode_registToPlugin 一致，
    // 直接挂在 TypeRoot 下)，使其出现在 Add 类型选择对话框中。
    ENodePtr eNodeType(new ENode());
    eNodeType->setName("ENode");
    eNodeType->getOrCreatMeta()->setClassName("ENode");
    eNodeType->getOrCreatMeta()->setParentClassNames({"Referenced"});
    ENodeMetaFunctionPtr eNodeFactory(new ENodeFactoryFun());
    eNodeFactory->setName("ENode_Fun_factory");
    eNodeFactory->setFunType(ENodeMetaFunction::FunType::CONSTRUCTOR);
    eNodeType->getOrCreatMeta()->addFunction(eNodeFactory);
    m_typeRoot->addChild(eNodeType);

    m_settingRoot = new ENode();
    m_settingRoot->setName("Setting Root");

    m_uiRoot = new ENode();
    m_uiRoot->setName("UI Root");
}

EManager::~EManager() = default;

EManager* EManager::instance()
{
    // 构造中递归防护: 构造期间 instance() 返回 nullptr。
    static bool constructing = false;
    if (m_instance == nullptr)
    {
        if (constructing)
        {
            return nullptr;
        }
        constructing = true;
        m_instance = new EManager();
        constructing = false;
    }
    return m_instance;
}

void EManager::addToNodeTypeRoot(ENodePtr itemType)
{
    m_typeRoot->addChild(itemType);
}

ENodePtr EManager::getTypeRoot()
{
    return m_typeRoot;
}

ENodePtr EManager::getSettingRoot()
{
    return m_settingRoot;
}

ENodePtr EManager::getUIRoot()
{
    return m_uiRoot;
}

EDocumentPtr EManager::newDocument()
{
    EDocumentPtr document(new EDocument());
    m_documents.push_back(document);
    m_currentDocument = document;

    for (const EDelegateNewDocument& newDocumentDelegate
         : m_newDocumentDelegates)
    {
        if (newDocumentDelegate.has_target())
        {
            newDocumentDelegate(document);
        }
    }

    return document;
}

EDocumentPtr EManager::getCurrentDocument() const
{
    return m_currentDocument;
}

void EManager::switchDocument(const EDocumentPtr& document)
{
    if (m_currentDocument == document)
    {
        return;
    }

    m_currentDocument = document;

    for (const EDelegateSwitchDocument& switchDocumentDelegate
         : m_switchDocumentDelegates)
    {
        if (switchDocumentDelegate.has_target())
        {
            switchDocumentDelegate(document);
        }
    }
}

void EManager::closeDocument(const EDocumentPtr& document)
{
    if (document == nullptr)
    {
        return;
    }

    // 关闭的是当前文档(如最后一个 tab)时清空当前文档，
    // 使关闭代理响应中 getCurrentDocument() 返回空。
    if (m_currentDocument == document)
    {
        m_currentDocument = nullptr;
    }

    m_documents.erase(
        std::remove(m_documents.begin(), m_documents.end(), document),
        m_documents.end());

    for (const EDelegateCloseDocument& closeDocumentDelegate
         : m_closeDocumentDelegates)
    {
        if (closeDocumentDelegate.has_target())
        {
            closeDocumentDelegate(document);
        }
    }
}

int EManager::registDelegateNewDocument(const EDelegateNewDocument& delegate)
{
    m_newDocumentDelegates.push_back(delegate);
    return delegate.getId();
}

void EManager::unregistDelegateNewDocument(int id)
{
    m_newDocumentDelegates.erase(
        std::remove_if(m_newDocumentDelegates.begin(),
                       m_newDocumentDelegates.end(),
                       [id](const EDelegateNewDocument& delegate)
                       {
                           return delegate.getId() == id;
                       }),
        m_newDocumentDelegates.end());
}

int EManager::registDelegateSwitchDocument(
    const EDelegateSwitchDocument& delegate)
{
    m_switchDocumentDelegates.push_back(delegate);
    return delegate.getId();
}

void EManager::unregistDelegateSwitchDocument(int id)
{
    m_switchDocumentDelegates.erase(
        std::remove_if(m_switchDocumentDelegates.begin(),
                       m_switchDocumentDelegates.end(),
                       [id](const EDelegateSwitchDocument& delegate)
                       {
                           return delegate.getId() == id;
                       }),
        m_switchDocumentDelegates.end());
}

int EManager::registDelegateCloseDocument(
    const EDelegateCloseDocument& delegate)
{
    m_closeDocumentDelegates.push_back(delegate);
    return delegate.getId();
}

void EManager::unregistDelegateCloseDocument(int id)
{
    m_closeDocumentDelegates.erase(
        std::remove_if(m_closeDocumentDelegates.begin(),
                       m_closeDocumentDelegates.end(),
                       [id](const EDelegateCloseDocument& delegate)
                       {
                           return delegate.getId() == id;
                       }),
        m_closeDocumentDelegates.end());
}

ENodePtr EManager::newNode(const EString& itemTypeName)
{
    ENodeVisitorFinder visitor;
    visitor.targetName = itemTypeName;
    visitor.travelENode(m_typeRoot);
    return newNode(visitor.targetNode);
}

ENodePtr EManager::newNode(ENodePtr typeNodePtr)
{
    ENodePtr newNodeReturn;
    if (typeNodePtr != nullptr)
    {
        const EString funName = typeNodePtr->getName() + "_Fun_factory";
        ENodeMetaFunctionPtr fun =
            typeNodePtr->getOrCreatMeta()->getFunction(funName);
        if (fun != nullptr)
        {
            EVariant result;
            fun->call(&result);
            ENode* newNodeRawPtr = reinterpret_cast<ENode*>(result.to_intptr_t());
            newNodeReturn = newNodeRawPtr;
        }
    }

    if (newNodeReturn != nullptr)
    {
        const EString className = newNodeReturn->getOrCreatMeta()->getClassName();
        const EString name = className
                           + "_"
                           + std::to_string(newNodeReturn->getId());
        newNodeReturn->setName(name);
    }

    return newNodeReturn;
}

bool EManager::isTypeOf(const EString& candidateType,
                            const EString& baseType) const
{
    if (candidateType.empty() || baseType.empty())
    {
        return false;
    }
    if (candidateType == baseType)
    {
        return true;
    }

    ENodePtr typeRoot = const_cast<EManager*>(this)->getTypeRoot();
    if (!typeRoot)
    {
        return false;
    }

    std::function<ENode*(ENode*)> findType = [&](ENode* node) -> ENode*
    {
        for (size_t i = 0; i < node->getChildCount(); ++i)
        {
            ENodePtr child = node->getChild(static_cast<int>(i));
            if (!child)
            {
                continue;
            }
            if (child->getName() == candidateType)
            {
                return child.get();
            }
            if (ENode* found = findType(child.get()))
            {
                return found;
            }
        }
        return nullptr;
    };

    ENode* typeNode = findType(typeRoot.get());
    if (!typeNode)
    {
        return false;
    }

    const std::vector<std::string> parents =
        typeNode->getOrCreatMeta()->getParentClassNames();
    return std::find(parents.begin(), parents.end(), baseType) != parents.end();
}

