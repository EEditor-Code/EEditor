// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_PLUGIN_WEB_CONFIG_MODEL
#define H_PLUGIN_WEB_CONFIG_MODEL

#include <Item/EItem.h>
#include <Item/EModel.h>
#include <Variant/EVariant.h>

#include <functional>
#include <memory>
#include <string>

/** Web 端配置模型：
 *  把 eeeditor.schema.json + eeeditor.config.json 映射成 EItem 树与动态 EItemMeta 属性，
 *  属性面板的修改经 getter/setter 回调写回模型，并推送 previewUpdate 给 daemon -> 预览页。
 */
class WebConfigModel
{
public:
    static WebConfigModel& instance();

    /**绑定展示模型（ExeWeb 的文档模型）与"按 itemId 选中"回调。*/
    void attach(const EModelPtr& model, std::function<void(int)> selectItemCallback);

    /**处理来自 JS 桥/daemon 的 JSON 消息（init/state/picked/applyResult/ready/error）。*/
    void handleBridgeMessage(const std::string& jsonText);

    // ---- panel actions ----
    void setPickMode(bool enabled);
    bool isPickMode() const;
    void applyChanges();
    void reloadFromDaemon();

    // ---- panel state ----
    bool hasSchema() const;
    bool isDirty() const;
    int previewCount() const;
    int editorCount() const;
    int paramCount() const;
    std::string projectName() const;
    std::string lastMessage() const;
    std::string lastDiff() const;

private:
    WebConfigModel();
    ~WebConfigModel();
    WebConfigModel(const WebConfigModel&) = delete;
    WebConfigModel& operator=(const WebConfigModel&) = delete;

    static void getPropertyThunk(intptr_t owner, EVariant& value);
    static void setPropertyThunk(intptr_t owner, const EVariant& value);

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

#endif // H_PLUGIN_WEB_CONFIG_MODEL
