#include "EUIProperty.h"

EUIProperty::EUIProperty()
{
    setName("EUIProperty");
    m_type = "EUIProperty";
}

EUIProperty::~EUIProperty()
{
}

EString EUIProperty::getType()
{
    return "EUIProperty";
}

void EUIProperty::setModel(const EModelPtr& model)
{
    m_model = model;
}

const EModelPtr& EUIProperty::getModel() const
{
    return m_model;
}
