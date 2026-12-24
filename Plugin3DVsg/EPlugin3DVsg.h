// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_EPlugin3DVsg
#define H_EPlugin3DVsg

#include <Plugin/EPlugin.h>
#include <ECommonDefines.h>
#include "DefinePlugin3DVsg.h"

class EPlugin3DVsg;
typedef ESmartPtr<EPlugin3DVsg> EPlugin3DVsgPtr;

/**3D 视图插件(vsg + vsgImGui + vsgXchange + LibVsg)。
 *  当前仅骨架: 依赖与插件注册已接好, 3D 场景/渲染功能待实现。*/
class DLL_Plugin3DVsg EPlugin3DVsg : public EPlugin
{
public:
    EPlugin3DVsg();
    virtual ~EPlugin3DVsg();

    virtual EString getName();
    virtual EString getDescription();
    virtual EString getMarkdownDocument();
    virtual void registThis();
};

/**Interface of Plugin3DVsg*/
extern "C" DLL_Plugin3DVsg EPluginPtr EPluginExportFunction();

#endif // H_EPlugin3DVsg
