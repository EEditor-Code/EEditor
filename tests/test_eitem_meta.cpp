#include "test_eitem_meta.h"
#include "test_check.h"

#include <Item/EItem.h>
#include <Item/EItemMeta.h>
#include <Item/EItemMetaFunction.h>
#include <Item/EItemMetaProperty.h>

void testEItemMeta()
{
    // === 类信息 ===
    EItemMetaPtr meta = new EItemMeta();
    CHECK(meta->getClassName().empty());
    CHECK(meta->getClassDescription().empty());
    CHECK(meta->getPropertyCount() == 0);
    CHECK(!meta->getProperty(0));
    CHECK(!meta->getProperty("missing"));

    meta->setClassName("EMyItem");
    meta->setClassDescription("my class description");
    CHECK(meta->getClassName() == "EMyItem");
    CHECK(meta->getClassDescription() == "my class description");

    // === 属性: 按名称+值快捷添加 ===
    meta->addProperty("count", EVariant(42));
    CHECK(meta->getPropertyCount() == 1);
    EItemMetaPropertyPtr countProp = meta->getProperty("count");
    CHECK(countProp.get() != nullptr);
    CHECK(countProp == meta->getProperty(0));
    CHECK(countProp->name == "count");
    CHECK(countProp->typeName == "int");
    CHECK(countProp->value.to_int() == 42);
    CHECK(countProp->regOrder > 0);
    CHECK(!meta->getProperty(1));
    CHECK(!meta->getProperty("nope"));

    // === 属性: 直接添加 EItemMetaProperty ===
    EItemMetaPropertyPtr titleProp = new EItemMetaProperty();
    titleProp->name = "title";
    titleProp->nameCN = "标题";
    titleProp->typeName = "EString";
    titleProp->value = EVariant(EString("hello"));
    titleProp->ifReadOnly = true;
    titleProp->groupName = "Tests";
    meta->addProperty(titleProp);
    CHECK(meta->getPropertyCount() == 2);
    CHECK(meta->getProperty("title") == titleProp.get());
    CHECK(titleProp->nameCN == "标题");
    CHECK(titleProp->ifReadOnly);
    CHECK(titleProp->regOrder > countProp->regOrder);

    // 同名属性: 名称索引指向最后一次注册
    EItemMetaPropertyPtr dupProp = new EItemMetaProperty();
    dupProp->name = "count";
    dupProp->typeName = "EString";
    dupProp->value = EVariant(EString("x"));
    meta->addProperty(dupProp);
    CHECK(meta->getPropertyCount() == 3);
    CHECK(meta->getProperty("count") == dupProp.get());

    // 调试字符串（此时还没有函数，避免 getStrForDebug 访问空返回属性）
    EString debugStr = meta->getStrForDebug();
    CHECK(debugStr.find("EMyItem") != EString::npos);
    CHECK(debugStr.find("count") != EString::npos);
    CHECK(debugStr.find("property count=3") != EString::npos);

    // === 函数 ===
    EItemMetaFunctionPtr fun = new EItemMetaFunction();
    fun->setName("doSomething");
    fun->setFunType(EItemMetaFunction::CLASS_MEMBER);
    fun->setOwner(0x1234);
    fun->setGroupName("Tests");
    fun->setIndex(7);
    meta->addFunction(fun);
    CHECK(meta->getFunctionCount() == 1);
    CHECK(meta->getFunction(0) == fun.get());
    CHECK(meta->getFunction("doSomething") == fun.get());
    CHECK(fun->getFunType() == EItemMetaFunction::CLASS_MEMBER);
    CHECK(fun->getOwner() == 0x1234);
    CHECK(fun->getIndex() == 7);
    CHECK(fun->getRegOrder() > 0);
    CHECK(!meta->getFunction(1));
    CHECK(!meta->getFunction("missing"));

    // === 父类链 ===
    meta->setParentClassNames({"Referenced", "EItem"});
    std::vector<std::string> parentNames = meta->getParentClassNames();
    CHECK(parentNames.size() == 2);
    CHECK(parentNames[0] == "Referenced");
    CHECK(parentNames[1] == "EItem");

    // === 属性组可见性 ===
    CHECK(meta->isPropertyGroupVisible("EItem"));
    meta->setPropertyGroupVisible("EItem", false);
    CHECK(!meta->isPropertyGroupVisible("EItem"));
    CHECK(meta->isPropertyGroupVisible("Other"));
    meta->setPropertyGroupVisible("EItem", true);
    CHECK(meta->isPropertyGroupVisible("EItem"));

    // === EItem 与 meta 的集成（构造函数 autogen）===
    EItem item;
    EItemMetaPtr itemMeta = item.getMeta();
    CHECK(itemMeta.get() != nullptr);
    CHECK(itemMeta->getClassName() == "EItem");
    CHECK(itemMeta->getPropertyCount() == 3);
    CHECK(itemMeta->getProperty("m_id").get() != nullptr);
    CHECK(itemMeta->getProperty("m_name").get() != nullptr);
    CHECK(itemMeta->getProperty("m_type").get() != nullptr);
    CHECK(item.getOrCreatMeta() == itemMeta.get());

    EItemMetaPropertyPtr idProp = itemMeta->getProperty("m_id");
    CHECK(idProp->ifReadOnly);
    CHECK(idProp->value.to_int() == item.getId());

    EItemMetaPropertyPtr nameProp = itemMeta->getProperty("m_name");
    CHECK(!nameProp->ifReadOnly);
    nameProp->setPropertyValue(EVariant(EString("hello")));
    CHECK(item.getName() == "hello");
    EVariant nameValue;
    nameProp->getPropertyValue(nameValue);
    CHECK(nameValue.to_EString() == "hello");

    EItemMetaPropertyPtr typeProp = itemMeta->getProperty("m_type");
    CHECK(typeProp->ifReadOnly);
}
