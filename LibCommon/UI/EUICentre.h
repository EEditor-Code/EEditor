// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_UI_CENTRE_H
#define E_UI_CENTRE_H

#include "EUIBase.h"
#include <DefineLibCommon.h>

/**
 * @brief Centre UI element
 *
 * EUICentre inherits from EUIBase and represents the central area control.
 * Central widgets can be added/removed under EUIMainWindow via addChild/removeChild.
 */
class COMMON_DLL EUICentre : public EUIBase
{
public:
    EUICentre();
    virtual ~EUICentre();

    virtual EString getType();
};

typedef ESmartPtr<EUICentre> EUICentrePtr;
typedef std::vector<EUICentrePtr> EUICentreList;

#endif // E_UI_CENTRE_H
