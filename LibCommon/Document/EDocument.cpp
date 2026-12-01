#include "EDocument.h"

EDocument::EDocument()
    : m_treeModel(new EModel())
{
}

EDocument::~EDocument() = default;

EModelPtr EDocument::getTreeModel() const
{
    return m_treeModel;
}

void EDocument::setTreeModel(const EModelPtr& model)
{
    m_treeModel = model;
}
