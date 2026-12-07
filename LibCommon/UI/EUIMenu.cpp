#include "EUIMenu.h"

EUIMenu::EUIMenu()
{
    setName("EUIMenu");
    m_type = "EUIMenu";
}

EUIMenu::~EUIMenu()
{
}

EString EUIMenu::getType()
{
    return "EUIMenu";
}
