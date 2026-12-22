// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "WebBridge.h"

#include "WebConfigModel.h"

#include <ECommonDefines.h>
#include <emscripten.h>

EM_JS(void, ee_web_bridge_send_js, (const char* json), {
    if (window.EEWebBridge && typeof window.EEWebBridge.send === 'function') {
        window.EEWebBridge.send(UTF8ToString(json));
    }
});

EM_JS(void, ee_web_bridge_reload_js, (), {
    if (window.EEWebBridge && typeof window.EEWebBridge.reload === 'function') {
        window.EEWebBridge.reload();
    }
});

/**JS 桥回调入口（web_bridge.js 通过 Module.ccall / Module._eeWebOnMessage 调用）。*/
extern "C" EMSCRIPTEN_KEEPALIVE void eeWebOnMessage(const char* json)
{
    WebConfigModel::instance().handleBridgeMessage(json != nullptr ? json : "");
}

void WebBridge::sendJson(const std::string& json)
{
    if (json.empty())
    {
        return;
    }
    ee_web_bridge_send_js(json.c_str());
}

void WebBridge::reloadFromDaemon()
{
    ee_web_bridge_reload_js();
}
