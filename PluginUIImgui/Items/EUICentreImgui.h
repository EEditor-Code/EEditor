// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_EUICentreImgui
#define H_EUICentreImgui

#include <Document/EDocument.h>
#include <UI/EUICentre.h>

#include "../Ext/ImGUICentrePanel.h"

class EUICentreImgui;
typedef ESmartPtr<EUICentreImgui> EUICentreImguiPtr;
typedef std::vector<EUICentreImguiPtr> EUICentreImguiList;

/**ImGui 中央区域控件 UI 项。*/
class EUICentreImgui : public EUICentre
{
public:
    EUICentreImgui();
    virtual ~EUICentreImgui();

    virtual void tickBegin();
    virtual void tick();
    virtual void tickEnd();

    /**获取该中心控件对应的 ImGui 窗口标题(显示名###唯一ID)。*/
    const EString& getWindowTitle() const;

    /**设置该中心控件对应的文档。*/
    void setDocument(const EDocumentPtr& document);

    /**获取该中心控件对应的文档。*/
    const EDocumentPtr& getDocument() const;

    /**对应 tab 是否已被用户点击关闭按钮关闭。*/
    bool isClosed() const;

private:
    PluginUIImgui::ImGUICentrePanel m_panel;
    EString m_windowTitle;
    EDocumentPtr m_document;
};

#endif // H_EUICentreImgui
