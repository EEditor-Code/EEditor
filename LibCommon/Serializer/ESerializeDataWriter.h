#ifndef E_SERIALIZE_DATA_WRITER_H
#define E_SERIALIZE_DATA_WRITER_H

#include <DefineLibCommon.h>
#include <Variant/EVariant.h>

#include <cstddef>
#include <cstdint>
#include <vector>

/**二进制写入器: 把基础类型/字符串/EVariant 按原始字节追加到输出缓冲。
 *  编码约定(供后续读取端对应):
 *   - int/long/double/向量/矩阵: 原始字节直写; bool: 1 字节;
 *   - EString: int 长度 + 原始字节;
 *   - EVariant: 1 字节类型标签 + 按类型载荷(列表带 uint32 元素个数)。*/
class COMMON_DLL ESerializeDataWriter
{
public:
    explicit ESerializeDataWriter(std::vector<uint8_t>& out);

    /**追加单个基础类型值的原始字节。*/
    template <typename T>
    void writeValue(const T& v)
    {
        writeRaw(&v, sizeof(T));
    }

    /**追加原始字节块。*/
    void writeRaw(const void* data, size_t size);

    void writeBool(bool v);
    void writeString(const EString& v);
    void writeVec2(const EVec2& v);
    void writeVec3(const EVec3& v);
    void writeVec4(const EVec4& v);
    void writeMatrix(const EMatrix4x4& v);
    void writeVariant(const EVariant& v);

private:
    std::vector<uint8_t>& m_out;
};

#endif // E_SERIALIZE_DATA_WRITER_H
