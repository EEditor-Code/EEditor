// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPlugin3DVsg.h"

#include <Plugin3DVsg_autogen.hpp>

EPlugin3DVsg::EPlugin3DVsg() = default;

EPlugin3DVsg::~EPlugin3DVsg() = default;

EString EPlugin3DVsg::getName()
{
    return EString("Plugin3DVsg");
}

EString EPlugin3DVsg::getDescription()
{
    return EString("VSG-based 3D view plugin (skeleton; functionality not implemented yet).");
}

void EPlugin3DVsg::registThis()
{
    Plugin3DVsg_registItem_autogen();
    ELOG_INFO("EPlugin3DVsg is registered");
}

EPluginPtr EPluginExportFunction()
{
    return new EPlugin3DVsg;
}
