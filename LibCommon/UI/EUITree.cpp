#include "EUITree.h"

EUITree::EUITree()
{
    setName("EUITree");
    m_type = "EUITree";
}

EUITree::~EUITree()
{
}

EString EUITree::getType()
{
    return "EUITree";
}

void EUITree::setModel(const EModelPtr& model)
{
    m_model = model;
}

const EModelPtr& EUITree::getModel() const
{
    return m_model;
}
