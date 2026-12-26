// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include "WebConfigModel.h"

#include "WebBridge.h"

#include <ECommonDefines.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaProperty.h>
#include <Variant/EVariant.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{

using json = nlohmann::json;

int hexDigit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool parseHexColor(const std::string& text, EColor& out)
{
    if (text.empty() || text[0] != '#')
    {
        return false;
    }
    std::string hex = text.substr(1);
    int r = 0, g = 0, b = 0, a = 255;
    if (hex.size() == 3)
    {
        int r1 = hexDigit(hex[0]), g1 = hexDigit(hex[1]), b1 = hexDigit(hex[2]);
        if (r1 < 0 || g1 < 0 || b1 < 0) return false;
        r = r1 * 17; g = g1 * 17; b = b1 * 17;
    }
    else if (hex.size() == 6 || hex.size() == 8)
    {
        int d[8] = {};
        for (size_t i = 0; i < hex.size(); ++i)
        {
            d[i] = hexDigit(hex[i]);
            if (d[i] < 0) return false;
        }
        r = d[0] * 16 + d[1];
        g = d[2] * 16 + d[3];
        b = d[4] * 16 + d[5];
        a = hex.size() == 8 ? d[6] * 16 + d[7] : 255;
    }
    else
    {
        return false;
    }
    out = EColor(r / 255.0, g / 255.0, b / 255.0, a / 255.0);
    return true;
}

int clampByte(double value)
{
    long v = static_cast<long>(std::lround(value * 255.0));
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    return static_cast<int>(v);
}

std::string colorToHex(const EColor& color)
{
    const int r = clampByte(color.r);
    const int g = clampByte(color.g);
    const int b = clampByte(color.b);
    const int a = clampByte(color.a);
    char buf[16] = {};
    if (a >= 255)
    {
        std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", r, g, b);
    }
    else
    {
        std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", r, g, b, a);
    }
    return std::string(buf);
}

std::string formatNumber(double value)
{
    char buf[64] = {};
    std::snprintf(buf, sizeof(buf), "%.4f", value);
    std::string text(buf);
    const size_t dot = text.find('.');
    if (dot != std::string::npos)
    {
        while (!text.empty() && text.back() == '0')
        {
            text.pop_back();
        }
        if (!text.empty() && text.back() == '.')
        {
            text.pop_back();
        }
    }
    if (text == "-0" || text.empty())
    {
        text = "0";
    }
    return text;
}

std::string jsonString(const json& j, const char* key, const std::string& fallback = std::string())
{
    if (j.contains(key) && j[key].is_string())
    {
        return j[key].get<std::string>();
    }
    return fallback;
}

} // namespace

struct WebConfigModel::Impl
{
    struct Option
    {
        std::string label;
        std::string value;
    };

    struct ParamState
    {
        std::string id;
        std::string label;
        std::string group;
        std::string type;
        std::string description;
        std::string bindingKind;
        std::string cssVar;
        std::string contentKey;
        std::string dataEeId;
        std::string unit;
        std::vector<Option> options;
        bool hasMin = false;
        bool hasMax = false;
        double minValue = 0.0;
        double maxValue = 0.0;
        std::string trueValue = "1";
        std::string falseValue = "0";

        // current value (per type)
        std::string strValue;
        double numValue = 0.0;
        bool boolValue = false;

        ENode* item = nullptr;
        ENodeMetaPropertyPtr valueProp;
    };

    EModelPtr model;
    std::function<void(int)> selectNodeCallback;
    std::string projectName = "Web Project";
    std::vector<std::unique_ptr<ParamState>> params;
    std::map<std::string, ParamState*> paramById;
    bool schemaLoaded = false;
    bool dirty = false;
    bool pickMode = false;
    int editors = 0;
    int previews = 0;
    std::string lastMessage = "Waiting for daemon...";
    std::string lastDiff;

    int enumIndex(const ParamState& state) const
    {
        for (size_t i = 0; i < state.options.size(); ++i)
        {
            if (state.options[i].value == state.strValue)
            {
                return static_cast<int>(i);
            }
        }
        return 0;
    }

    std::string cssValue(const ParamState& state) const
    {
        switch (state.type[0])
        {
            case 'c': // color
                return state.strValue;
            case 'i': // int
                return std::to_string(static_cast<long long>(std::llround(state.numValue))) + state.unit;
            case 'l': // length
            case 'n': // number
                return formatNumber(state.numValue) + state.unit;
            case 'e': // enum
                return state.strValue;
            case 'b': // bool
                return state.boolValue ? state.trueValue : state.falseValue;
            case 't': // text
                return state.strValue;
            default:
                return state.strValue;
        }
    }

    EVariant variantOf(const ParamState& state) const
    {
        if (state.type == "color")
        {
            EColor color;
            parseHexColor(state.strValue, color);
            return EVariant(color);
        }
        if (state.type == "int")
        {
            return EVariant(static_cast<int>(std::lround(state.numValue)));
        }
        if (state.type == "length" || state.type == "number")
        {
            return EVariant(state.numValue);
        }
        if (state.type == "bool")
        {
            return EVariant(state.boolValue);
        }
        if (state.type == "enum")
        {
            return EVariant(enumIndex(state));
        }
        return EVariant(EString(state.strValue.c_str()));
    }

    void applyJsonValue(ParamState& state, const json& value)
    {
        if (state.type == "color")
        {
            if (value.is_string())
            {
                EColor color;
                if (parseHexColor(value.get<std::string>(), color))
                {
                    state.strValue = colorToHex(color);
                }
            }
        }
        else if (state.type == "int")
        {
            if (value.is_number())
            {
                double v = std::round(value.get<double>());
                if (state.hasMin && v < state.minValue) v = state.minValue;
                if (state.hasMax && v > state.maxValue) v = state.maxValue;
                state.numValue = v;
            }
        }
        else if (state.type == "length" || state.type == "number")
        {
            if (value.is_number())
            {
                double v = value.get<double>();
                if (state.hasMin && v < state.minValue) v = state.minValue;
                if (state.hasMax && v > state.maxValue) v = state.maxValue;
                state.numValue = v;
            }
        }
        else if (state.type == "bool")
        {
            if (value.is_boolean())
            {
                state.boolValue = value.get<bool>();
            }
        }
        else if (state.type == "enum")
        {
            bool found = false;
            if (value.is_string())
            {
                const std::string text = value.get<std::string>();
                for (const Option& option : state.options)
                {
                    if (option.value == text)
                    {
                        state.strValue = option.value;
                        found = true;
                        break;
                    }
                }
            }
            if (!found && !state.options.empty())
            {
                if (state.strValue.empty())
                {
                    state.strValue = state.options[0].value;
                }
            }
        }
        else // text
        {
            if (value.is_string())
            {
                state.strValue = value.get<std::string>();
            }
        }
    }

    void setVariant(ParamState& state, const EVariant& value)
    {
        if (state.type == "color")
        {
            if (value.m_type == EVariant::COLOR)
            {
                state.strValue = colorToHex(value.to_EColor());
            }
        }
        else if (state.type == "int")
        {
            double v = 0.0;
            if (value.m_type == EVariant::INT)
            {
                v = static_cast<double>(value.to_int());
            }
            else if (value.m_type == EVariant::DOUBLE)
            {
                v = value.to_double();
            }
            v = std::round(v);
            if (state.hasMin && v < state.minValue) v = state.minValue;
            if (state.hasMax && v > state.maxValue) v = state.maxValue;
            state.numValue = v;
        }
        else if (state.type == "length" || state.type == "number")
        {
            double v = 0.0;
            if (value.m_type == EVariant::DOUBLE)
            {
                v = value.to_double();
            }
            else if (value.m_type == EVariant::INT)
            {
                v = static_cast<double>(value.to_int());
            }
            else if (value.m_type == EVariant::LONG)
            {
                v = static_cast<double>(value.to_long());
            }
            if (state.hasMin && v < state.minValue) v = state.minValue;
            if (state.hasMax && v > state.maxValue) v = state.maxValue;
            state.numValue = v;
        }
        else if (state.type == "bool")
        {
            if (value.m_type == EVariant::BOOL)
            {
                state.boolValue = value.to_bool();
            }
        }
        else if (state.type == "enum")
        {
            if (value.m_type == EVariant::INT)
            {
                const int index = value.to_int();
                if (index >= 0 && index < static_cast<int>(state.options.size()))
                {
                    state.strValue = state.options[static_cast<size_t>(index)].value;
                }
            }
        }
        else
        {
            if (value.m_type == EVariant::STRING)
            {
                state.strValue = value.to_EString().c_str();
            }
        }
    }

    void sendPreviewUpdate()
    {
        json cssVars = json::object();
        json content = json::object();
        for (const auto& ptr : params)
        {
            const ParamState& state = *ptr;
            if (state.bindingKind == "token" && !state.cssVar.empty())
            {
                cssVars[state.cssVar] = cssValue(state);
            }
            else if (state.bindingKind == "content" && !state.dataEeId.empty())
            {
                content[state.dataEeId] = state.strValue;
            }
        }
        json message = {
            {"type", "previewUpdate"},
            {"cssVars", cssVars},
            {"content", content}
        };
        WebBridge::sendJson(message.dump());
    }

    std::string buildConfigJson() const
    {
        json values = json::object();
        for (const auto& ptr : params)
        {
            const ParamState& state = *ptr;
            if (state.type == "color" || state.type == "enum" || state.type == "text")
            {
                values[state.id] = state.strValue;
            }
            else if (state.type == "int")
            {
                values[state.id] = static_cast<int>(std::lround(state.numValue));
            }
            else if (state.type == "length" || state.type == "number")
            {
                values[state.id] = state.numValue;
            }
            else if (state.type == "bool")
            {
                values[state.id] = state.boolValue;
            }
        }
        json config = {{"version", 1}, {"values", values}};
        return config.dump();
    }

    void rebuildTree()
    {
        if (model == nullptr)
        {
            ELOG_WARN("WebConfig: no EModel attached");
            return;
        }
        ENodePtr root = model->getRoot();
        if (root == nullptr)
        {
            ELOG_WARN("WebConfig: model has no root");
            return;
        }

        // 重建前清空旧树并通知 UI 取消选中（避免属性面板访问已释放的旧项）
        root->removeChildrenAll();
        if (selectNodeCallback)
        {
            selectNodeCallback(0);
        }
        for (auto& ptr : params)
        {
            ptr->item = nullptr;
            ptr->valueProp = nullptr;
        }

        root->setName(projectName.c_str());

        std::vector<std::pair<std::string, ENodePtr>> groups;
        for (auto& ptr : params)
        {
            ParamState& state = *ptr;

            ENodePtr groupNode;
            for (auto& entry : groups)
            {
                if (entry.first == state.group)
                {
                    groupNode = entry.second;
                    break;
                }
            }
            if (groupNode == nullptr && !state.group.empty())
            {
                groupNode = new ENode();
                groupNode->setName(state.group.c_str());
                root->addChild(groupNode);
                groups.push_back({state.group, groupNode});
            }

            ENodePtr item(new ENode());
            item->setName(state.label.c_str());
            item->setAttached(reinterpret_cast<intptr_t>(&state));
            state.item = item.get();
            if (groupNode != nullptr)
            {
                groupNode->addChild(item);
            }
            else
            {
                root->addChild(item);
            }

            ENodeMetaPtr meta(new ENodeMeta());
            meta->setClassName(state.label.c_str());
            meta->setClassDescription(state.description.c_str());

            // ---- editable value property ----
            ENodeMetaPropertyPtr valueProp(new ENodeMetaProperty());
            valueProp->name = "value";
            valueProp->nameCN = state.label.c_str();
            valueProp->description = state.description.c_str();
            valueProp->descriptionEN = state.description.c_str();
            valueProp->m_owner = reinterpret_cast<intptr_t>(item.get());
            valueProp->m_funGetProperty = &WebConfigModel::getPropertyThunk;
            valueProp->m_funSetProperty = &WebConfigModel::setPropertyThunk;
            valueProp->ifShowUI = true;
            if (state.type == "color")
            {
                valueProp->typeName = "EColor";
                EColor color;
                parseHexColor(state.strValue, color);
                valueProp->value = EVariant(color);
            }
            else if (state.type == "int")
            {
                valueProp->typeName = "int";
                valueProp->unitName = state.unit.c_str();
                valueProp->value = EVariant(static_cast<int>(std::lround(state.numValue)));
                if (state.hasMin)
                {
                    valueProp->minValue = EVariant(static_cast<int>(state.minValue));
                }
                if (state.hasMax)
                {
                    valueProp->maxValue = EVariant(static_cast<int>(state.maxValue));
                }
            }
            else if (state.type == "length" || state.type == "number")
            {
                valueProp->typeName = "double";
                valueProp->unitName = state.unit.c_str();
                valueProp->value = EVariant(state.numValue);
                if (state.hasMin)
                {
                    valueProp->minValue = EVariant(state.minValue);
                }
                if (state.hasMax)
                {
                    valueProp->maxValue = EVariant(state.maxValue);
                }
            }
            else if (state.type == "bool")
            {
                valueProp->typeName = "bool";
                valueProp->value = EVariant(state.boolValue);
            }
            else if (state.type == "enum")
            {
                valueProp->typeName = "int";
                valueProp->ifEnum = true;
                for (size_t i = 0; i < state.options.size(); ++i)
                {
                    valueProp->enumNames[static_cast<int>(i)] =
                        EString(state.options[i].label.c_str());
                }
                valueProp->value = EVariant(enumIndex(state));
            }
            else
            {
                valueProp->typeName = "EString";
                valueProp->value = EVariant(EString(state.strValue.c_str()));
            }
            meta->addProperty(valueProp);
            state.valueProp = valueProp;

            // ---- readonly binding info property ----
            ENodeMetaPropertyPtr bindingProp(new ENodeMetaProperty());
            bindingProp->typeName = "EString";
            bindingProp->ifReadOnly = true;
            bindingProp->ifShowUI = true;
            if (state.bindingKind == "token")
            {
                bindingProp->name = "cssVar";
                bindingProp->value = EVariant(EString(state.cssVar.c_str()));
            }
            else
            {
                bindingProp->name = "dataEeId";
                bindingProp->value = EVariant(EString(state.dataEeId.c_str()));
            }
            meta->addProperty(bindingProp);

            item->setMeta(meta);
        }

        ELOG_INFO("WebConfig: tree rebuilt (%s, %d params)",
                  projectName.c_str(), static_cast<int>(params.size()));
    }

    void loadSchemaAndConfig(const json& schema, const json& config)
    {
        // 1. 清空旧数据（旧树会在 rebuildTree 中销毁）
        params.clear();
        paramById.clear();
        schemaLoaded = false;

        projectName = jsonString(schema, "project", "Web Project");

        const json values = (config.is_object() && config.contains("values") && config["values"].is_object())
            ? config["values"]
            : json::object();

        const json paramsJson = (schema.contains("params") && schema["params"].is_array())
            ? schema["params"]
            : json::array();

        for (const auto& pj : paramsJson)
        {
            if (!pj.is_object())
            {
                continue;
            }
            auto statePtr = std::make_unique<ParamState>();
            ParamState& state = *statePtr;
            state.id = jsonString(pj, "id");
            if (state.id.empty())
            {
                continue;
            }
            state.label = jsonString(pj, "label", state.id);
            state.group = jsonString(pj, "group", "Parameters");
            state.type = jsonString(pj, "type", "text");
            state.description = jsonString(pj, "description");
            state.unit = jsonString(pj, "unit");

            if (pj.contains("binding") && pj["binding"].is_object())
            {
                const json& binding = pj["binding"];
                state.bindingKind = jsonString(binding, "kind");
                state.cssVar = jsonString(binding, "cssVar");
                state.contentKey = jsonString(binding, "contentKey");
                state.dataEeId = jsonString(binding, "dataEeId");
            }
            if (state.cssVar.empty()) state.cssVar = jsonString(pj, "cssVar");
            if (state.contentKey.empty()) state.contentKey = jsonString(pj, "contentKey");
            if (state.dataEeId.empty()) state.dataEeId = jsonString(pj, "dataEeId");

            state.trueValue = jsonString(pj, "trueValue", "1");
            state.falseValue = jsonString(pj, "falseValue", "0");
            if (pj.contains("min") && pj["min"].is_number())
            {
                state.hasMin = true;
                state.minValue = pj["min"].get<double>();
            }
            if (pj.contains("max") && pj["max"].is_number())
            {
                state.hasMax = true;
                state.maxValue = pj["max"].get<double>();
            }
            if (pj.contains("options") && pj["options"].is_array())
            {
                for (const auto& opt : pj["options"])
                {
                    if (!opt.is_object())
                    {
                        continue;
                    }
                    Option option;
                    option.value = jsonString(opt, "value");
                    option.label = jsonString(opt, "label", option.value);
                    state.options.push_back(option);
                }
            }

            // 2. 默认值 -> 配置值
            if (pj.contains("default"))
            {
                applyJsonValue(state, pj["default"]);
            }
            if (values.contains(state.id))
            {
                applyJsonValue(state, values[state.id]);
            }

            paramById[state.id] = statePtr.get();
            params.push_back(std::move(statePtr));
        }

        schemaLoaded = true;
        rebuildTree();
        sendPreviewUpdate();

        lastMessage = "Loaded " + std::to_string(params.size()) + " parameters from schema";
        lastDiff.clear();
        dirty = false;
        ELOG_INFO("WebConfig: loaded schema '%s' (%d params)",
                  projectName.c_str(), static_cast<int>(params.size()));
    }

    void selectByPicked(const std::string& dataEeId, const std::string& selector)
    {
        ParamState* matched = nullptr;
        for (const auto& ptr : params)
        {
            ParamState& state = *ptr;
            if (state.bindingKind != "content")
            {
                continue;
            }
            if (!dataEeId.empty() && state.dataEeId == dataEeId)
            {
                matched = &state;
                break;
            }
            if (dataEeId.empty() && !selector.empty() && !state.dataEeId.empty()
                && selector.find("data-ee-id=\"" + state.dataEeId + "\"") != std::string::npos)
            {
                matched = &state;
                break;
            }
        }

        if (matched == nullptr)
        {
            lastMessage = "Picked element has no mapped parameter: "
                + (dataEeId.empty() ? selector : dataEeId);
            ELOG_INFO("WebConfig: %s", lastMessage.c_str());
            return;
        }

        if (matched->item != nullptr && selectNodeCallback)
        {
            selectNodeCallback(matched->item->getId());
        }
        lastMessage = "Picked " + dataEeId + " -> " + matched->id;
        ELOG_INFO("WebConfig: %s", lastMessage.c_str());

        if (pickMode)
        {
            pickMode = false;
            json message = {{"type", "pickMode"}, {"enabled", false}};
            WebBridge::sendJson(message.dump());
        }
        if (!matched->dataEeId.empty())
        {
            json select = {{"type", "select"}, {"dataEeId", matched->dataEeId}};
            WebBridge::sendJson(select.dump());
        }
    }

    void dispatchInit(const json& schema, const json& config)
    {
        loadSchemaAndConfig(schema, config);
    }
};

WebConfigModel::WebConfigModel()
    : m_impl(new Impl())
{
}

WebConfigModel::~WebConfigModel() = default;

WebConfigModel& WebConfigModel::instance()
{
    static WebConfigModel s_instance;
    return s_instance;
}

void WebConfigModel::attach(const EModelPtr& model,
                            std::function<void(int)> selectNodeCallback)
{
    m_impl->model = model;
    m_impl->selectNodeCallback = std::move(selectNodeCallback);
}

void WebConfigModel::handleBridgeMessage(const std::string& jsonText)
{
    json msg;
    try
    {
        msg = json::parse(jsonText);
    }
    catch (const std::exception& e)
    {
        ELOG_ERROR("WebConfig: invalid bridge JSON: %s", e.what());
        return;
    }
    if (!msg.is_object())
    {
        return;
    }

    const std::string type = jsonString(msg, "type");
    if (type == "init")
    {
        const json schema = msg.contains("schema") ? msg["schema"] : json::object();
        const json config = msg.contains("config") ? msg["config"] : json::object();
        m_impl->dispatchInit(schema, config);
    }
    else if (type == "state")
    {
        m_impl->editors = msg.value("editors", 0);
        m_impl->previews = msg.value("previews", 0);
        if (!m_impl->schemaLoaded || m_impl->lastMessage == "Waiting for daemon...")
        {
            m_impl->lastMessage = m_impl->previews > 0
                ? "Connected to preview"
                : "Editor connected; waiting for preview...";
        }
    }
    else if (type == "picked")
    {
        m_impl->selectByPicked(jsonString(msg, "dataEeId"), jsonString(msg, "selector"));
    }
    else if (type == "ready")
    {
        m_impl->lastMessage = "Preview ready";
        ELOG_INFO("WebConfig: preview ready (%s)", jsonString(msg, "url").c_str());
    }
    else if (type == "applyResult")
    {
        const bool ok = msg.value("ok", false);
        const std::string message = jsonString(msg, "message");
        m_impl->lastMessage = message.empty() ? (ok ? "Applied" : "Apply failed") : message;
        m_impl->lastDiff = jsonString(msg, "diff");
        if (ok)
        {
            m_impl->dirty = false;
        }
        ELOG_INFO("WebConfig: apply %s: %s", ok ? "ok" : "failed",
                  m_impl->lastMessage.c_str());
        if (!m_impl->lastDiff.empty())
        {
            ELOG_INFO("WebConfig diff:\n%s", m_impl->lastDiff.c_str());
        }
    }
    else if (type == "error")
    {
        m_impl->lastMessage = "Error: " + jsonString(msg, "message");
        ELOG_ERROR("WebConfig: %s", m_impl->lastMessage.c_str());
    }
}

void WebConfigModel::setPickMode(bool enabled)
{
    m_impl->pickMode = enabled;
    json message = {{"type", "pickMode"}, {"enabled", enabled}};
    WebBridge::sendJson(message.dump());
    m_impl->lastMessage = enabled
        ? "Pick mode: click an element in the preview"
        : "Pick mode off";
    ELOG_INFO("WebConfig: pick mode %s", enabled ? "ON" : "OFF");
}

bool WebConfigModel::isPickMode() const
{
    return m_impl->pickMode;
}

void WebConfigModel::applyChanges()
{
    if (!m_impl->schemaLoaded)
    {
        m_impl->lastMessage = "No schema loaded; cannot apply";
        return;
    }
    json config = json::parse(m_impl->buildConfigJson());
    json message = {{"type", "apply"}, {"config", config}};
    WebBridge::sendJson(message.dump());
    m_impl->lastMessage = "Applying changes...";
    ELOG_INFO("WebConfig: apply requested");
}

void WebConfigModel::reloadFromDaemon()
{
    WebBridge::reloadFromDaemon();
    m_impl->lastMessage = "Reloading schema/config...";
}

bool WebConfigModel::hasSchema() const { return m_impl->schemaLoaded; }
bool WebConfigModel::isDirty() const { return m_impl->dirty; }
int WebConfigModel::previewCount() const { return m_impl->previews; }
int WebConfigModel::editorCount() const { return m_impl->editors; }
int WebConfigModel::paramCount() const { return static_cast<int>(m_impl->params.size()); }
std::string WebConfigModel::projectName() const { return m_impl->projectName; }
std::string WebConfigModel::lastMessage() const { return m_impl->lastMessage; }
std::string WebConfigModel::lastDiff() const { return m_impl->lastDiff; }

void WebConfigModel::getPropertyThunk(intptr_t owner, EVariant& value)
{
    ENode* item = reinterpret_cast<ENode*>(owner);
    if (item == nullptr)
    {
        return;
    }
    auto* state = reinterpret_cast<Impl::ParamState*>(item->getAttached());
    if (state == nullptr)
    {
        return;
    }
    value = instance().m_impl->variantOf(*state);
}

void WebConfigModel::setPropertyThunk(intptr_t owner, const EVariant& value)
{
    ENode* item = reinterpret_cast<ENode*>(owner);
    if (item == nullptr)
    {
        return;
    }
    auto* state = reinterpret_cast<Impl::ParamState*>(item->getAttached());
    if (state == nullptr)
    {
        return;
    }
    WebConfigModel& self = instance();
    self.m_impl->setVariant(*state, value);
    self.m_impl->dirty = true;
    self.m_impl->lastMessage = "Modified: " + state->id;
    self.m_impl->sendPreviewUpdate();
}
