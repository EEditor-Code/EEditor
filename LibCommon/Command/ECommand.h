#ifndef E_COMMAND_H
#define E_COMMAND_H 1

#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Item/EItem.h>
#include <Item/EItemMeta.h>
#include <Delegate/delegate.h>
#include <vector>
#include <cstdint>

#define STR_NEW_VALUE "newValue"
#define STR_OLD_VALUE "oldValue"
#define STR_TAG_PROPERTY "tagProperty"
#define STR_TAG_ITEM "tagItem"
#define STR_PROP_NAME "propName"

class ECommand;
/**ECommand 的引用计数智能指针。*/
typedef ESmartPtr<ECommand> ECommandPtr;

using EDelegateUndoRedo = EDelegate<void(EItem*)>;

/**命令基类: 表示一次可撤销/重做的操作。
 * 派生命令在执行时注册 Undo/Redo 委托, 撤销/重做时按注册顺序回放。*/
class COMMON_DLL ECommand : public EItem
{
public:

    enum STATE
    {
        NORMAL,
        UNDO,
        REDO
    };

    ECommand();
    virtual ~ECommand();

    void setState(STATE s);
    STATE getState();

    void registUndoDelegate(EDelegateUndoRedo e);
    void registRedoDelegate(EDelegateUndoRedo e);

    void executeUndo(EItem* item);
    void executeRedo(EItem* item);

    void setSerializedData(const std::vector<uint8_t>& data);
    const std::vector<uint8_t>& getSerializedData() const;

    virtual EString getStrForDebug();

protected:
    STATE m_state;
    std::vector<EDelegateUndoRedo> m_delegateListUndo;
    std::vector<EDelegateUndoRedo> m_delegateListRedo;
    std::vector<uint8_t> m_serializedData;
};

#endif // !E_COMMAND_H
