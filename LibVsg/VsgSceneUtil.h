// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef H_LIBVSG_SCENE_UTIL
#define H_LIBVSG_SCENE_UTIL

#include <DefineLibVsg.h>

#include <vsg/app/CommandGraph.h> // 成员 ref_ptr<CommandGraph>
#include <vsg/app/RenderGraph.h>  // 成员 ref_ptr<RenderGraph>
#include <vsg/app/Viewer.h>       // 成员 ref_ptr<Viewer>
#include <vsg/app/Window.h>       // 成员 ref_ptr<Window>
#include <vsg/core/ref_ptr.h>
#include <vsgImGui/RenderImGui.h> // 成员 ref_ptr<vsgImGui::RenderImGui>

#include <atomic>

/**
 * @brief vsg 上下文(单例) —— 跨插件共享的 vsg 对象集中持有处
 *
 * 参考 EEditor2 Plugin3DVsg 的 VsgSceneUtil(场景上下文单例)。EEditor-open 侧先收拢窗口宿主
 * 相关的 vsg 对象: viewer / window / commandGraph / renderGraph / renderImGui(原
 * ImGUIMainWindow::Impl 的成员)。未来 Plugin3DVsg 等插件可直接通过本单例取同一套 vsg
 * 设备/窗口/渲染图, 不再各自持有或重复创建 vsg 对象; 后续的 sceneRoot / contentRoot 等
 * 场景图成员也在此扩展。
 *
 * ⚠️ 生命周期: 由宿主在骨架建好后调用 setContext() 装配, 关闭时必须 clearContext() ——
 *    本类持 ref_ptr 会保活整个 vsg 图(viewer/window/ImGui 上下文), 不清就是泄漏。
 *    释放顺序由 clearContext() 内部保证(先 renderImGui, 最后 window/设备)。
 *
 * ⚠️ 线程: vsg::Viewer 默认 _threading=false, record/事件/UI 回调都在主线程, 本类无需加锁。
 */
class LIBVSG_DLL VsgSceneUtil
{
public:
    /**单例(Meyers singleton; C++11 起函数内 static 初始化线程安全)*/
    static VsgSceneUtil& instance();

    VsgSceneUtil(const VsgSceneUtil&) = delete;
    VsgSceneUtil& operator=(const VsgSceneUtil&) = delete;

    // ===== 上下文装配(宿主调用) =====

    /**装配 vsg 上下文。宿主把骨架建好后调一次; 传空表示未就绪。*/
    void setContext(vsg::ref_ptr<vsg::Viewer> viewer,
                    vsg::ref_ptr<vsg::Window> window,
                    vsg::ref_ptr<vsg::CommandGraph> commandGraph,
                    vsg::ref_ptr<vsg::RenderGraph> renderGraph,
                    vsg::ref_ptr<vsgImGui::RenderImGui> renderImGui);

    /**清除上下文(宿主关闭时调, 见类注释的生命周期说明)。
     *  内部按 renderImGui → renderGraph → commandGraph → viewer → window 的顺序释放,
     *  保证 ImGui 上下文在后端设备/窗口销毁之前析构。*/
    void clearContext();

    vsg::ref_ptr<vsg::Viewer> viewer() const { return m_viewer; }
    vsg::ref_ptr<vsg::Window> window() const { return m_window; }
    vsg::ref_ptr<vsg::CommandGraph> commandGraph() const { return m_commandGraph; }
    vsg::ref_ptr<vsg::RenderGraph> renderGraph() const { return m_renderGraph; }
    vsg::ref_ptr<vsgImGui::RenderImGui> renderImGui() const { return m_renderImGui; }

    /**上下文是否就绪(viewer 与 window 均非空)*/
    bool ready() const { return m_viewer != nullptr && m_window != nullptr; }

    // ===== 按需渲染请求(跨线程安全) =====
    // 渲染由宿主窗口按需调度: 空闲时不提交帧; 任何会改变画面/ImGui 状态的
    // 外部事件(模型/属性/日志/3D 场景/相机/IME 文本等)都应调用 requestRedraw()。
    // 动画、连续相机操作等需要持续出帧时调用 setContinuousRendering(true),
    // 结束后再置 false 回到按需模式。

    /**请求下一帧重绘(任意线程可调)。*/
    void requestRedraw();
    /**主线程消费重绘请求: 有请求返回 true 并清除。*/
    bool consumeRedrawRequest();
    /**设置/查询连续渲染模式(打开时每轮调度都会出帧)。*/
    void setContinuousRendering(bool enabled);
    bool continuousRendering() const;

    /**把 vsg 日志重定向到应用 ELOG(LibCommon log)。幂等;
     *  建议宿主在创建任何 vsg 对象之前调用一次(原 ImGUIMainWindow 的 ImGUIVsgLogger 迁入)。*/
    static void installELogLogger();

private:
    VsgSceneUtil() = default;
    ~VsgSceneUtil() = default;

    vsg::ref_ptr<vsg::Viewer> m_viewer;
    vsg::ref_ptr<vsg::Window> m_window;
    vsg::ref_ptr<vsg::CommandGraph> m_commandGraph;
    vsg::ref_ptr<vsg::RenderGraph> m_renderGraph;
    vsg::ref_ptr<vsgImGui::RenderImGui> m_renderImGui;

    std::atomic<bool> m_redrawRequested{false};
    std::atomic<bool> m_continuousRendering{false};
};

#endif // H_LIBVSG_SCENE_UTIL
