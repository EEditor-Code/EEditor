#ifndef E_SERIALIZER_H
#define E_SERIALIZER_H

#include <vector>
#include <cstdint>
#include <DefineLibCommon.h>
#include <Item/EItem.h>

/**序列化器(单例): 将 EItem 树序列化为二进制字节流。*/
class COMMON_DLL ESerializer
{
public:
    ~ESerializer();
    static ESerializer* instance();

    /**将 item 树序列化为二进制数据(节点表 + 父子边表); 成功返回 true。*/
    bool serialToData(EItem* root, std::vector<uint8_t>& out);

    /**从 serialToData 生成的二进制数据重建 EItem 树(恢复节点属性与父子拓扑);
     *  数据非法、类型未注册或流不完整时返回空指针。*/
    EItemPtr unserialFromData(const std::vector<uint8_t>& data);

private:
    ESerializer();
    static ESerializer* m_instance;
};

#endif
