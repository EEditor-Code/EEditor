// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EUICentre.h"

EUICentre::EUICentre()
{
    setName("EUICentre");
    m_type = "EUICentre";
    m_location = LocationCentral;
}

EUICentre::~EUICentre()
{
}

EString EUICentre::getType()
{
    return "EUICentre";
}
