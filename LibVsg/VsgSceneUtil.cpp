// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#include <VsgSceneUtil.h>

#include <ECommonDefines.h>
#include <log/log.h>

#include <vsg/io/Logger.h>

namespace
{

/**vsg 日志重定向到应用 ELOG(原 PluginUIImgui/ImGUIMainWindow 的 ImGUIVsgLogger 迁入)。*/
class VsgELogLogger : public vsg::Inherit<vsg::Logger, VsgELogLogger>
{
public:
    VsgELogLogger() = default;

    void flush() override {}

protected:
    void debug_implementation(const std::string_view& message) override
    {
        ELOG_DEBUG("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void info_implementation(const std::string_view& message) override
    {
        ELOG_INFO("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void warn_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG(WARN): %.*s", static_cast<int>(message.size()), message.data());
    }
    void error_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG: %.*s", static_cast<int>(message.size()), message.data());
    }
    void fatal_implementation(const std::string_view& message) override
    {
        ELOG_ERROR("VSG(FATAL): %.*s", static_cast<int>(message.size()), message.data());
    }
};

} // namespace

VsgSceneUtil& VsgSceneUtil::instance()
{
    static VsgSceneUtil s_instance;
    return s_instance;
}

void VsgSceneUtil::setContext(vsg::ref_ptr<vsg::Viewer> viewer,
                              vsg::ref_ptr<vsg::Window> window,
                              vsg::ref_ptr<vsg::CommandGraph> commandGraph,
                              vsg::ref_ptr<vsg::RenderGraph> renderGraph,
                              vsg::ref_ptr<vsgImGui::RenderImGui> renderImGui)
{
    m_viewer = viewer;
    m_window = window;
    m_commandGraph = commandGraph;
    m_renderGraph = renderGraph;
    m_renderImGui = renderImGui;
}

void VsgSceneUtil::clearContext()
{
    // 释放顺序有语义: 先 ImGui 上下文(其析构销毁 ImGui 后端 Vulkan 对象与 ImPlot/ImGui 上下文),
    // 且必须发生在 viewer/window(设备)析构之前(与原 ImGUIMainWindow::shutdown 一致)。
    m_renderImGui = {};
    m_renderGraph = {};
    m_commandGraph = {};
    m_viewer = {};
    m_window = {};
    m_redrawRequested.store(false);
    m_continuousRendering.store(false);
}

void VsgSceneUtil::requestRedraw()
{
    m_redrawRequested.store(true);
}

bool VsgSceneUtil::consumeRedrawRequest()
{
    return m_redrawRequested.exchange(false);
}

void VsgSceneUtil::setContinuousRendering(bool enabled)
{
    m_continuousRendering.store(enabled);
}

bool VsgSceneUtil::continuousRendering() const
{
    return m_continuousRendering.load();
}

void VsgSceneUtil::installELogLogger()
{
    if (dynamic_cast<VsgELogLogger*>(vsg::Logger::instance().get()) != nullptr)
    {
        return;
    }
    vsg::Logger::instance() = VsgELogLogger::create();
}
