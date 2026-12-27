#include "ESerializeDataReader.h"

#include <cstring>

ESerializeDataReader::ESerializeDataReader(const std::vector<uint8_t>& data)
    : m_data(data.data())
    , m_size(data.size())
    , m_pos(0)
    , m_ok(!data.empty())
{
}

bool ESerializeDataReader::readRaw(void* dst, size_t size)
{
    if (!m_ok || size > m_size - m_pos)
    {
        m_ok = false;
        return false;
    }
    if (size > 0)
    {
        std::memcpy(dst, m_data + m_pos, size);
        m_pos += size;
    }
    return true;
}

bool ESerializeDataReader::readBool(bool& v)
{
    uint8_t b = 0;
    if (!readValue(b))
    {
        return false;
    }
    v = (b != 0);
    return true;
}

bool ESerializeDataReader::readString(EString& v)
{
    int len = 0;
    if (!readValue(len) || len < 0
        || static_cast<size_t>(len) > m_size - m_pos)
    {
        m_ok = false;
        return false;
    }
    v.assign(reinterpret_cast<const char*>(m_data + m_pos),
             static_cast<size_t>(len));
    m_pos += static_cast<size_t>(len);
    return true;
}

bool ESerializeDataReader::readVec2(EVec2& v)
{
    return readValue(v.x) && readValue(v.y);
}

bool ESerializeDataReader::readVec3(EVec3& v)
{
    return readValue(v.x) && readValue(v.y) && readValue(v.z);
}

bool ESerializeDataReader::readVec4(EVec4& v)
{
    return readValue(v.x) && readValue(v.y)
        && readValue(v.z) && readValue(v.w);
}

bool ESerializeDataReader::readMatrix(EMatrix4x4& v)
{
    for (int i = 0; i < 16; ++i)
    {
        if (!readValue(v.dataVec[i]))
        {
            return false;
        }
    }
    return true;
}

bool ESerializeDataReader::readVariant(EVariant& v)
{
    uint8_t typeByte = 0;
    if (!readValue(typeByte))
    {
        return false;
    }
    const EVariant::EVariantType type =
        static_cast<EVariant::EVariantType>(typeByte);

    switch (type)
    {
    case EVariant::INT:
    {
        int val = 0;
        if (!readValue(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::DOUBLE:
    {
        double val = 0.0;
        if (!readValue(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::BOOL:
    {
        bool val = false;
        if (!readBool(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::LONG:
    {
        long val = 0;
        if (!readValue(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::VEC2:
    {
        EVec2 val;
        if (!readVec2(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::VEC3:
    {
        EVec3 val;
        if (!readVec3(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::VEC4:
    {
        EVec4 val;
        if (!readVec4(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::COLOR:
    {
        EVec4 val;
        if (!readVec4(val))
        {
            return false;
        }
        v = EColor(val.x, val.y, val.z, val.w);
        break;
    }
    case EVariant::MATRIX_4X4:
    {
        EMatrix4x4 val;
        if (!readMatrix(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::STRING:
    {
        EString val;
        if (!readString(val))
        {
            return false;
        }
        v = val;
        break;
    }
    case EVariant::FILEINFO:
    {
        EString path;
        if (!readString(path))
        {
            return false;
        }
        v = EFileInfo(path);
        break;
    }
    case EVariant::NODE_PTR:
    {
        intptr_t val = 0;
        if (!readValue(val))
        {
            return false;
        }
        // 直接写字段(operator=(intptr_t) 仅在 _WIN32 下提供)
        v.clear();
        v.m_type = EVariant::NODE_PTR;
        v.value_ptr = val;
        break;
    }
    case EVariant::NODE_REF:
    {
        int id = 0;
        EString typeName;
        if (!readValue(id) || !readString(typeName))
        {
            return false;
        }
        ENodeRef ref(id, typeName);
        // 空引用(id<=0)构造时忽略 typeName, 这里保留目标类型约束。
        ref.setTypeName(typeName);
        v = ref;
        break;
    }
    case EVariant::EMPTY:
        v.clear();
        break;
    case EVariant::INT_LIST:
    {
        uint32_t count = 0;
        if (!readValue(count) || count > m_size - m_pos)
        {
            m_ok = false;
            return false;
        }
        EIntList list(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            if (!readValue(list[static_cast<size_t>(i)]))
            {
                return false;
            }
        }
        v = list;
        break;
    }
    case EVariant::DOUBLE_LIST:
    {
        uint32_t count = 0;
        if (!readValue(count) || count > m_size - m_pos)
        {
            m_ok = false;
            return false;
        }
        EDoubleList list(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            if (!readValue(list[static_cast<size_t>(i)]))
            {
                return false;
            }
        }
        v = list;
        break;
    }
    case EVariant::STRING_LIST:
    {
        uint32_t count = 0;
        if (!readValue(count) || count > m_size - m_pos)
        {
            m_ok = false;
            return false;
        }
        EStringList list;
        list.reserve(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            EString item;
            if (!readString(item))
            {
                return false;
            }
            list.push_back(item);
        }
        v = list;
        break;
    }
    case EVariant::BOOL_LIST:
    {
        uint32_t count = 0;
        if (!readValue(count) || count > m_size - m_pos)
        {
            m_ok = false;
            return false;
        }
        EBoolList list;
        list.reserve(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            bool item = false;
            if (!readBool(item))
            {
                return false;
            }
            list.push_back(item);
        }
        v = list;
        break;
    }
    default:
        m_ok = false;
        return false;
    }
    return m_ok;
}
