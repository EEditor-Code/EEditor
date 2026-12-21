// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 nwpu052009 <ljwangcumtb@163.com>

#ifndef E_FILE_DIALOG_H
#define E_FILE_DIALOG_H

#include <DefineLibCommon.h>
#include <Variant/EString.h>

/**系统文件对话框(类似 QFileDialog 的静态接口)。
 *  须在 UI 主线程调用；取消或失败返回空串/空列表。*/
class COMMON_DLL EFileDialog
{
public:
    /**选择单个文件。
     *  filter 采用 Qt 风格: "Log Files (*.log *.txt);;All Files (*.*)"
     *  也支持简单模式串: "*.log;*.txt"。返回空串表示取消。*/
    static EString getOpenFileName(const EString& caption = EString(),
                                   const EString& dir = EString(),
                                   const EString& filter = EString());

    /**选择多个文件。返回空列表表示取消。*/
    static EStringList getOpenFileNames(const EString& caption = EString(),
                                        const EString& dir = EString(),
                                        const EString& filter = EString());

    /**选择保存文件路径(写文件对话框)。
     *  defaultFileName 为默认文件名；返回空串表示取消。*/
    static EString getSaveFileName(const EString& caption = EString(),
                                   const EString& dir = EString(),
                                   const EString& filter = EString(),
                                   const EString& defaultFileName = EString());

    /**选择文件夹。返回空串表示取消。*/
    static EString getExistingDirectory(const EString& caption = EString(),
                                        const EString& dir = EString());
};

#endif // E_FILE_DIALOG_H
