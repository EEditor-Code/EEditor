// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_WEB_CONFIG_BRIDGE
#define H_PLUGIN_WEB_CONFIG_BRIDGE

#include <string>

/** C++ -> JS / JS -> C++ 桥：与 ExeWeb/web_bridge.js 配合。
 *  - C++ 发消息：WebBridge::sendJson() -> window.EEWebBridge.send(json)
 *  - JS 收消息：调用导出的 eeWebOnMessage(json) -> WebConfigModel::handleBridgeMessage
 */
class WebBridge
{
public:
    /**把一条 JSON 消息发送给 JS 桥（daemon WebSocket）。*/
    static void sendJson(const std::string& json);

    /**请求 JS 桥重新拉取 schema/config（用户点 Reload）。*/
    static void reloadFromDaemon();
};

#endif // H_PLUGIN_WEB_CONFIG_BRIDGE
