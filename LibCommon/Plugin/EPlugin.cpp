// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "EPlugin.h"

EPlugin::EPlugin() = default;

EPlugin::~EPlugin() = default;

EString EPlugin::getMarkdownDocument()
{
    return EString();
}

void EPlugin::addDependencyPluginName(const EString& name)
{
    m_dependencies.push_back(name);
}

void EPlugin::registThis()
{
}

void EPlugin::beforeInitThis()
{
}

void EPlugin::initThis()
{
}

void EPlugin::afterInitThis()
{
}
