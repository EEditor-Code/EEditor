#include "EManager.h"
#include <Item/EItemVisitorFinder.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

EManager* EManager::m_instance = nullptr;

EManager::EManager()
{
    m_typeRoot = new EItem();
    m_typeRoot->setName("TypeRoot");

    m_settingRoot = new EItem();
    m_settingRoot->setName("Setting Root");

    m_uiRoot = new EItem();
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

void EManager::addToItemTypeRoot(EItemPtr itemType)
{
    m_typeRoot->addChild(itemType);
}

EItemPtr EManager::getTypeRoot()
{
    return m_typeRoot;
}

EItemPtr EManager::getSettingRoot()
{
    return m_settingRoot;
}

EItemPtr EManager::getUIRoot()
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

void EManager::setCurrentDocument(const EDocumentPtr& document)
{
    m_currentDocument = document;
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

EItemPtr EManager::newItem(const EString& itemTypeName)
{
    EItemVisitorFinder visitor;
    visitor.targetName = itemTypeName;
    visitor.travelEItem(m_typeRoot);
    return newItem(visitor.targetItem);
}

EItemPtr EManager::newItem(EItemPtr typeItemPtr)
{
    EItemPtr newItemReturn;
    if (typeItemPtr != nullptr)
    {
        const EString funName = typeItemPtr->getName() + "_Fun_factory";
        EItemMetaFunctionPtr fun =
            typeItemPtr->getOrCreatMeta()->getFunction(funName);
        if (fun != nullptr)
        {
            EVariant result;
            fun->call(&result);
            EItem* newItemRawPtr = reinterpret_cast<EItem*>(result.to_intptr_t());
            newItemReturn = newItemRawPtr;
        }
    }

    if (newItemReturn != nullptr)
    {
        const EString className = newItemReturn->getOrCreatMeta()->getClassName();
        const EString name = className
                           + "_"
                           + std::to_string(newItemReturn->getId());
        newItemReturn->setName(name);
    }

    return newItemReturn;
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

    EItemPtr typeRoot = const_cast<EManager*>(this)->getTypeRoot();
    if (!typeRoot)
    {
        return false;
    }

    std::function<EItem*(EItem*)> findType = [&](EItem* node) -> EItem*
    {
        for (size_t i = 0; i < node->getChildCount(); ++i)
        {
            EItemPtr child = node->getChild(static_cast<int>(i));
            if (!child)
            {
                continue;
            }
            if (child->getName() == candidateType)
            {
                return child.get();
            }
            if (EItem* found = findType(child.get()))
            {
                return found;
            }
        }
        return nullptr;
    };

    EItem* typeNode = findType(typeRoot.get());
    if (!typeNode)
    {
        return false;
    }

    const std::vector<std::string> parents =
        typeNode->getOrCreatMeta()->getParentClassNames();
    return std::find(parents.begin(), parents.end(), baseType) != parents.end();
}

