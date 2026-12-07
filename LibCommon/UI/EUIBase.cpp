#include "EUIBase.h"

EUIBase::EUIBase()
{
    m_location = LocationCentral;
}

EUIBase::~EUIBase()
{
}

void EUIBase::setText(const char* text)
{
    m_text = EString(text);
}

EString EUIBase::getText() const
{
    return m_text;
}

void EUIBase::tickBegin()
{
}

void EUIBase::tick()
{
}

void EUIBase::tickEnd()
{
}
