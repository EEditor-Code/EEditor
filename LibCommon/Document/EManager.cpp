#include "EManager.h"
#include <Item/EItemVisitorFinder.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

EManager* EManager::m_instance = nullptr;

EManager::EManager()
{
    m_itemTypeRoot = new EItem();
    m_itemTypeRoot->setName("TypeRoot");

    m_itemSettingRoot = new EItem();
    m_itemSettingRoot->setName("Setting Root");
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
    m_itemTypeRoot->addChild(itemType);
}

EItemPtr EManager::getItemTypeRoot()
{
    return m_itemTypeRoot;
}

EItemPtr EManager::getItemSettingRoot()
{
    return m_itemSettingRoot;
}

EDocumentPtr EManager::newDocument()
{
    EDocumentPtr document(new EDocument());
    m_documents.push_back(document);
    m_currentDocument = document;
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

EItemPtr EManager::newItem(const EString& itemTypeName)
{
    EItemVisitorFinder visitor;
    visitor.targetName = itemTypeName;
    visitor.travelEItem(m_itemTypeRoot);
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

    EItemPtr typeRoot = const_cast<EManager*>(this)->getItemTypeRoot();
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

