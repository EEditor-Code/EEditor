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
