#include "EUIToolBar.h"

EUIToolBar::EUIToolBar()
{
    setName("EUIToolBar");
    m_type = "EUIToolBar";
}

EUIToolBar::~EUIToolBar()
{
}

EString EUIToolBar::getType()
{
    return "EUIToolBar";
}
