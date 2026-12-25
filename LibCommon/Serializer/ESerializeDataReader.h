#ifndef E_SERIALIZE_DATA_READER_H
#define E_SERIALIZE_DATA_READER_H

#include <DefineLibCommon.h>
#include <Variant/EVariant.h>

#include <cstddef>
#include <cstdint>
#include <vector>

/**二进制读取器: 按 serialToData 的编码约定从字节流顺序读出数据(ESerializeDataWriter 的对应端)。
 *  任一步读取失败即 ok() 为 false, 后续读取直接失败, 不会越界。*/
class COMMON_DLL ESerializeDataReader
{
public:
    explicit ESerializeDataReader(const std::vector<uint8_t>& data);

    bool ok() const { return m_ok; }

    /**读取单个基础类型值。*/
    template <typename T>
    bool readValue(T& v)
    {
        return readRaw(&v, sizeof(T));
    }

    /**读取原始字节块。*/
    bool readRaw(void* dst, size_t size);

    bool readBool(bool& v);
    bool readString(EString& v);
    bool readVec2(EVec2& v);
    bool readVec3(EVec3& v);
    bool readVec4(EVec4& v);
    bool readMatrix(EMatrix4x4& v);
    bool readVariant(EVariant& v);

private:
    const uint8_t* m_data;
    size_t m_size;
    size_t m_pos;
    bool m_ok;
};

#endif // E_SERIALIZE_DATA_READER_H
