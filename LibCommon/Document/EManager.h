#ifndef E_MANAGER_H
#define E_MANAGER_H

#include <DefineLibCommon.h>
#include <ECommonDefines.h>
#include <Item/EItem.h>

/**EItem 类型管理器：用 EItem 对象表示类型，维护类型树与对象创建。*/
class COMMON_DLL EManager
{
public:
    static EManager* instance();

    void addToItemTypeRoot(EItemPtr itemType);

    EItemPtr getItemTypeRoot();
    EItemPtr getItemSettingRoot();

    /**按类型名创建对象（工厂函数由反射注册）。*/
    EItemPtr newItem(const EString& itemTypeName);
    /**按类型节点创建对象。*/
    EItemPtr newItem(EItemPtr typeItemPtr);

    /**类型 is-a 判定。*/
    bool isTypeOf(const EString& candidateType, const EString& baseType) const;

protected:
    EItemPtr m_itemTypeRoot;
    EItemPtr m_itemSettingRoot;

    EManager();
    virtual ~EManager();

    static EManager* m_instance;
};

#endif // E_MANAGER_H
