#ifndef E_UI_BASE_H
#define E_UI_BASE_H

#include <Item/EItem.h>
#include <DefineLibCommon.h>

/**
 * @brief Base class for all UI elements
 * 
 * EUIBase inherits from EItem and provides common UI functionality.
 * All UI components should inherit from this class.
 */
class COMMON_DLL EUIBase : public EItem
{
public:
    EUIBase();
    virtual ~EUIBase();

    virtual void setText(const char* text);
    EString getText() const;

    /**进入 UI 容器上下文，例如 Begin 一个 ImGui 窗口。*/
    virtual void tickBegin();
    /**绘制自身内容。*/
    virtual void tick();
    /**离开 UI 容器上下文，例如 End 一个 ImGui 窗口。*/
    virtual void tickEnd();

    enum LocationInParent
    {
        LocationLeft = 0,
        LocationRight = 1,
        LocationTop = 2,
        LocationBottom = 3,
        LocationCentral = 4
    };

    void setLocationInParent(LocationInParent location) { m_location = location; }
    LocationInParent locationInParent() const { return m_location; }

    /**
     * @brief Get the central widget pointer (CentralTabManager/QTabWidget) as void*
     * @return Pointer to the central tab widget, nullptr if not applicable
     */
    virtual void* getCentralWidgetPtr() const { return nullptr; }

    /**
     * @brief Get the underlying native widget pointer as void*
     * (Qt types are not visible in LibCommon, so the raw pointer is returned)
     * Sub classes should override this to return their own native widget.
     */
    virtual void* getNativePtr() const { return m_nativePtr; }

    void* m_nativePtr = nullptr;

protected:
    EString m_text;
    LocationInParent m_location;
};

typedef ESmartPtr<EUIBase> EUIBasePtr;
typedef std::vector<EUIBasePtr> EUIBaseList;

#endif // E_UI_BASE_H
