#include "ESerializeDataWriter.h"

#include <ECommonDefines.h>

ESerializeDataWriter::ESerializeDataWriter(std::vector<uint8_t>& out)
    : m_out(out)
{
}

void ESerializeDataWriter::writeRaw(const void* data, size_t size)
{
    if (data == nullptr || size == 0)
    {
        return;
    }
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    m_out.insert(m_out.end(), bytes, bytes + size);
}

void ESerializeDataWriter::writeBool(bool v)
{
    const uint8_t b = v ? 1 : 0;
    writeValue(b);
}

void ESerializeDataWriter::writeString(const EString& v)
{
    writeValue(static_cast<int>(v.size()));
    writeRaw(v.data(), v.size());
}

void ESerializeDataWriter::writeVec2(const EVec2& v)
{
    writeValue(v.x);
    writeValue(v.y);
}

void ESerializeDataWriter::writeVec3(const EVec3& v)
{
    writeValue(v.x);
    writeValue(v.y);
    writeValue(v.z);
}

void ESerializeDataWriter::writeVec4(const EVec4& v)
{
    writeValue(v.x);
    writeValue(v.y);
    writeValue(v.z);
    writeValue(v.w);
}

void ESerializeDataWriter::writeMatrix(const EMatrix4x4& v)
{
    for (int i = 0; i < 16; ++i)
    {
        writeValue(v.dataVec[i]);
    }
}

void ESerializeDataWriter::writeVariant(const EVariant& v)
{
    writeValue(static_cast<uint8_t>(v.m_type));

    switch (v.m_type)
    {
    case EVariant::INT:
        writeValue(v.value_int);
        break;
    case EVariant::DOUBLE:
        writeValue(v.value_double);
        break;
    case EVariant::BOOL:
        writeBool(v.value_bool);
        break;
    case EVariant::LONG:
        writeValue(v.value_long);
        break;
    case EVariant::VEC2:
        writeVec2(v.to_EVec2());
        break;
    case EVariant::VEC3:
        writeVec3(v.to_EVec3());
        break;
    case EVariant::VEC4:
        writeVec4(v.to_EVec4());
        break;
    case EVariant::COLOR:
        writeVec4(static_cast<const EVec4&>(v.to_EColor()));
        break;
    case EVariant::MATRIX_4X4:
        writeMatrix(v.to_EMatrix4x4());
        break;
    case EVariant::STRING:
        writeString(v.to_EString());
        break;
    case EVariant::FILEINFO:
        writeString(v.to_EFileInfo().getFilePath());
        break;
    case EVariant::NODE_PTR:
        writeValue(v.value_ptr);
        break;
    case EVariant::NODE_REF:
    {
        const ENodeRef& ref = v.to_ENodeRef();
        writeValue(ref.getId());
        writeString(ref.getTypeName());
        break;
    }
    case EVariant::EMPTY:
        break;
    case EVariant::INT_LIST:
    {
        const EIntList& list = v.to_EIntList();
        writeValue(static_cast<uint32_t>(list.size()));
        for (const int& item : list)
        {
            writeValue(item);
        }
        break;
    }
    case EVariant::DOUBLE_LIST:
    {
        const EDoubleList& list = v.to_EDoubleList();
        writeValue(static_cast<uint32_t>(list.size()));
        for (const double& item : list)
        {
            writeValue(item);
        }
        break;
    }
    case EVariant::STRING_LIST:
    {
        const EStringList& list = v.to_EStringList();
        writeValue(static_cast<uint32_t>(list.size()));
        for (const EString& item : list)
        {
            writeString(item);
        }
        break;
    }
    case EVariant::BOOL_LIST:
    {
        const EBoolList& list = v.to_EBoolList();
        writeValue(static_cast<uint32_t>(list.size()));
        for (const bool item : list)
        {
            writeBool(item);
        }
        break;
    }
    default:
        ELOG_WARN("ESerializeDataWriter: unknown EVariant type %d, skipped",
                  static_cast<int>(v.m_type));
        break;
    }
}
