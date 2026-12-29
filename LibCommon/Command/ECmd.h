// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_CMD_H
#define E_CMD_H 1

#include <DefineLibCommon.h>
#include <SmartPtr/ESmartPtr.h>
#include <Variant/EString.h>

class ECmd;
/**ECmd 的引用计数智能指针。*/
typedef ESmartPtr<ECmd> ECmdPtr;

/**命令基类: 表示一次可撤销/重做的操作。
 * 每种操作派生一个子类: 子类自行收集所需的数据并实现 undo()/redo();
 * ECmdManager 负责命令栈管理并调用对应虚函数。*/
class COMMON_DLL ECmd : public Referenced
{
public:
    ECmd();
    virtual ~ECmd();

    /**撤销本次操作(恢复到执行前状态)。*/
    virtual void undo() = 0;
    /**重做本次操作(重新应用到执行后状态)。*/
    virtual void redo() = 0;

    /**命令显示名(供菜单/日志显示, 如 "Add Node")。*/
    virtual EString getDescription() const;
};

#endif // !E_CMD_H
