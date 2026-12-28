#include "EDocument.h"

#include <ECommonDefines.h>
#include <Serializer/ESerializer.h>

#include <filesystem>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

EDocument::EDocument()
    : m_treeModel(new EModel())
{
}

EDocument::~EDocument() = default;

EModelPtr EDocument::getTreeModel() const
{
    return m_treeModel;
}

void EDocument::setTreeModel(const EModelPtr& model)
{
    m_treeModel = model;
}

bool EDocument::saveToFile(const EString& filePath)
{
    if (filePath.empty() || m_treeModel == nullptr)
    {
        return false;
    }
    ENodePtr root = m_treeModel->getRoot();
    if (root == nullptr)
    {
        return false;
    }

    ESerializer* serializer = ESerializer::instance();
    if (serializer == nullptr)
    {
        return false;
    }
    std::vector<uint8_t> data;
    if (!serializer->serialToData(root.get(), data))
    {
        ELOG_ERROR("EDocument::saveToFile: serialToData failed");
        return false;
    }

    std::ofstream out(fs::u8path(filePath),
                      std::ios::binary | std::ios::trunc);
    if (!out.is_open())
    {
        ELOG_ERROR("EDocument::saveToFile: cannot open file '%s'",
                   filePath.c_str());
        return false;
    }
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size()));
    out.flush();
    if (!out.good())
    {
        ELOG_ERROR("EDocument::saveToFile: write failed '%s'", filePath.c_str());
        return false;
    }
    return true;
}

bool EDocument::readFromFile(const EString& filePath)
{
    if (filePath.empty())
    {
        return false;
    }

    std::ifstream in(fs::u8path(filePath), std::ios::binary | std::ios::ate);
    if (!in.is_open())
    {
        ELOG_ERROR("EDocument::readFromFile: cannot open file '%s'",
                   filePath.c_str());
        return false;
    }
    const std::streamoff fileSize = in.tellg();
    if (fileSize <= 0)
    {
        ELOG_ERROR("EDocument::readFromFile: invalid file size '%s'",
                   filePath.c_str());
        return false;
    }

    std::vector<uint8_t> data(static_cast<size_t>(fileSize));
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(data.data()),
            static_cast<std::streamsize>(fileSize));
    if (in.gcount() != static_cast<std::streamsize>(fileSize))
    {
        ELOG_ERROR("EDocument::readFromFile: read failed '%s'", filePath.c_str());
        return false;
    }

    ESerializer* serializer = ESerializer::instance();
    if (serializer == nullptr)
    {
        return false;
    }
    ENodePtr root = serializer->unserialFromData(data);
    if (root == nullptr)
    {
        ELOG_ERROR("EDocument::readFromFile: unserialFromData failed '%s'",
                   filePath.c_str());
        return false;
    }

    if (m_treeModel == nullptr)
    {
        m_treeModel = new EModel();
    }
    m_treeModel->setRoot(root);
    return true;
}
