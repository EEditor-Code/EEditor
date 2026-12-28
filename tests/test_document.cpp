#include "test_document.h"
#include "test_check.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

#include <Document/EDocument.h>
#include <Document/EManager.h>
#include <Node/EModel.h>
#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaProperty.h>
#include <Variant/EVariant.h>

namespace
{

namespace fs = std::filesystem;

/**递归检查树中全部节点的 model 指针均指向 expectedModel。*/
bool allNodesBelongToModel(const ENodePtr& node, EModel* expectedModel)
{
    if (node == nullptr)
    {
        return false;
    }
    if (node->getModel() != expectedModel)
    {
        return false;
    }
    for (size_t i = 0; i < node->getChildCount(); ++i)
    {
        if (!allNodesBelongToModel(node->getChild(static_cast<int>(i)),
                                   expectedModel))
        {
            return false;
        }
    }
    return true;
}

/**读取整个文件字节(用于比较两次保存结果是否一致)。*/
bool readFileBytes(const fs::path& path, std::vector<uint8_t>& out)
{
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open())
    {
        return false;
    }
    const std::streamoff size = in.tellg();
    if (size < 0)
    {
        return false;
    }
    out.resize(static_cast<size_t>(size));
    in.seekg(0, std::ios::beg);
    if (size > 0)
    {
        in.read(reinterpret_cast<char*>(out.data()),
                static_cast<std::streamsize>(size));
        if (in.gcount() != static_cast<std::streamsize>(size))
        {
            return false;
        }
    }
    return true;
}

fs::path tempPath(const char* fileName)
{
    return fs::temp_directory_path() / fileName;
}

void testDocumentConstructorAndTreeModel()
{
    EDocumentPtr document(new EDocument());
    EModelPtr model = document->getTreeModel();
    CHECK(model != nullptr);
    if (model != nullptr)
    {
        ENodePtr root = model->getRoot();
        CHECK(root != nullptr);
        if (root != nullptr)
        {
            CHECK(root->getName() == "Tree Root");
            CHECK(root->getModel() == model.get());
            CHECK(root->getParentCount() == 0);
            CHECK(root->getChildCount() == 0);
        }
        CHECK(model->getSelectedNodes().empty());
        CHECK(model->getLastSelection() == nullptr);
    }

    // 不同文档的模型与根节点互相独立
    EDocumentPtr other(new EDocument());
    CHECK(other->getTreeModel() != nullptr);
    CHECK(other->getTreeModel().get() != model.get());
    CHECK(other->getTreeModel()->getRoot().get()
          != document->getTreeModel()->getRoot().get());

    // getTreeModel / setTreeModel 往返
    EModelPtr replacement(new EModel());
    document->setTreeModel(replacement);
    CHECK(document->getTreeModel() == replacement);
    CHECK(document->getTreeModel()->getRoot()->getModel()
          == replacement.get());

    // 允许置空(后续 readFromFile 会补建模型)
    document->setTreeModel(EModelPtr());
    CHECK(document->getTreeModel() == nullptr);
}

void testDocumentSaveReadRoundTrip()
{
    std::error_code ec;
    const fs::path filePath =
        fs::temp_directory_path() / fs::u8path("eeditor_文档_document_test.bin");
    const fs::path copyPath = tempPath("eeditor_document_copy_test.bin");
    fs::remove(filePath, ec);
    fs::remove(copyPath, ec);

    EDocumentPtr document(new EDocument());
    EModelPtr model = document->getTreeModel();
    ENodePtr root = model->getRoot();
    CHECK(root != nullptr);
    if (root == nullptr)
    {
        return;
    }

    ENodePtr childA(new ENode());
    childA->setName("DocChildA");
    ENodePtr childB(new ENode());
    childB->setName("DocChildB");
    ENodePtr grandChild(new ENode());
    grandChild->setName("DocGrandChild");
    CHECK(root->addChild(childA));
    CHECK(root->addChild(childB));
    CHECK(childA->addChild(grandChild));
    CHECK(childA->getModel() == model.get());
    CHECK(grandChild->getModel() == model.get());

    const EString pathStr = filePath.u8string(); // 含中文的 UTF-8 路径
    CHECK(document->saveToFile(pathStr));
    CHECK(fs::exists(filePath, ec));
    std::vector<uint8_t> savedBytes;
    CHECK(readFileBytes(filePath, savedBytes));
    CHECK(!savedBytes.empty());

    // 读取到新文档: 模型根整体替换, 所有节点重新绑定到新模型
    EDocumentPtr loadedDoc(new EDocument());
    ENodePtr oldLoadedRoot = loadedDoc->getTreeModel()->getRoot();
    CHECK(loadedDoc->readFromFile(pathStr));

    EModelPtr loadedModel = loadedDoc->getTreeModel();
    ENodePtr loadedRoot = loadedModel->getRoot();
    CHECK(loadedRoot != nullptr);
    if (loadedRoot == nullptr)
    {
        fs::remove(filePath, ec);
        fs::remove(copyPath, ec);
        return;
    }
    CHECK(loadedRoot.get() != oldLoadedRoot.get());
    CHECK(oldLoadedRoot->getModel() == nullptr); // 旧根解除 model 绑定
    CHECK(loadedRoot->getId() == root->getId());
    CHECK(loadedRoot->getName() == "Tree Root");
    CHECK(loadedRoot->getModel() == loadedModel.get());
    CHECK(allNodesBelongToModel(loadedRoot, loadedModel.get()));
    CHECK(loadedRoot->getChildCount() == 2);
    CHECK(loadedRoot->getChild(0)->getName() == "DocChildA");
    CHECK(loadedRoot->getChild(1)->getName() == "DocChildB");
    CHECK(loadedRoot->getChild(0)->getParent(0) == loadedRoot.get());

    ENodePtr loadedA = loadedRoot->getChild(0);
    CHECK(loadedA->getChildCount() == 1);
    CHECK(loadedA->getChild(0)->getName() == "DocGrandChild");
    CHECK(loadedA->getChild(0)->getId() == grandChild->getId());
    CHECK(loadedA->getChild(0)->getParent(0) == loadedA.get());
    CHECK(loadedModel->getNodeById(childB->getId()) != nullptr);
    CHECK(loadedModel->getNodeById(grandChild->getId()) != nullptr);
    CHECK(loadedModel->getNodeById(grandChild->getId())->getName()
          == "DocGrandChild");

    // 原文档不受读取影响
    CHECK(model->getRoot().get() == root.get());
    CHECK(root->getChildCount() == 2);
    CHECK(allNodesBelongToModel(root, model.get()));

    // 恢复后的文档再保存, 与第一次保存的文件字节完全一致
    CHECK(loadedDoc->saveToFile(copyPath.u8string()));
    std::vector<uint8_t> copyBytes;
    CHECK(readFileBytes(copyPath, copyBytes));
    CHECK(savedBytes == copyBytes);

    // 覆盖保存: 修改源文档后再次保存并读取到同一文档, 根再次被替换
    ENodePtr childC(new ENode());
    childC->setName("DocChildC");
    CHECK(root->addChild(childC));
    CHECK(document->saveToFile(pathStr));

    ENodePtr previousLoadedRoot = loadedDoc->getTreeModel()->getRoot();
    CHECK(loadedDoc->readFromFile(pathStr));
    CHECK(loadedDoc->getTreeModel().get() == loadedModel.get()); // 复用同一模型
    ENodePtr reloadedRoot = loadedDoc->getTreeModel()->getRoot();
    CHECK(reloadedRoot != nullptr);
    if (reloadedRoot != nullptr)
    {
        CHECK(reloadedRoot.get() != previousLoadedRoot.get());
        CHECK(previousLoadedRoot->getModel() == nullptr);
        CHECK(reloadedRoot->getModel() == loadedModel.get());
        CHECK(allNodesBelongToModel(reloadedRoot, loadedModel.get()));
        CHECK(reloadedRoot->getChildCount() == 3);
        CHECK(reloadedRoot->getChild(0)->getName() == "DocChildA");
        CHECK(reloadedRoot->getChild(1)->getName() == "DocChildB");
        CHECK(reloadedRoot->getChild(2)->getName() == "DocChildC");
    }

    fs::remove(filePath, ec);
    fs::remove(copyPath, ec);
}

void testDocumentReadClearsSelection()
{
    std::error_code ec;
    const fs::path filePath = tempPath("eeditor_document_selection_test.bin");
    fs::remove(filePath, ec);

    EDocumentPtr document(new EDocument());
    EModelPtr model = document->getTreeModel();
    ENodePtr root = model->getRoot();
    CHECK(root != nullptr);
    if (root == nullptr)
    {
        return;
    }
    ENodePtr child(new ENode());
    child->setName("SelectMe");
    CHECK(root->addChild(child));

    model->OnSelectionChanged({ child });
    CHECK(model->getLastSelection() == child.get());

    const EString pathStr = filePath.u8string();
    CHECK(document->saveToFile(pathStr));
    CHECK(document->readFromFile(pathStr));

    CHECK(document->getTreeModel().get() == model.get());
    CHECK(model->getSelectedNodes().empty()); // 根被替换后清空选择集
    CHECK(model->getLastSelection() == nullptr);
    CHECK(child->getModel() == nullptr);      // 旧树节点解除 model 绑定

    ENodePtr loadedRoot = model->getRoot();
    CHECK(loadedRoot != nullptr);
    if (loadedRoot != nullptr)
    {
        CHECK(loadedRoot->getModel() == model.get());
        CHECK(loadedRoot->getChildCount() == 1);
        CHECK(loadedRoot->getChild(0)->getName() == "SelectMe");
        CHECK(loadedRoot->getChild(0)->getModel() == model.get());
    }

    fs::remove(filePath, ec);
}

void testDocumentReadCreatesModelWhenMissing()
{
    std::error_code ec;
    const fs::path filePath = tempPath("eeditor_document_null_model_test.bin");
    fs::remove(filePath, ec);

    // 先用正常文档生成文件
    EDocumentPtr source(new EDocument());
    ENodePtr sourceChild(new ENode());
    sourceChild->setName("NullModelChild");
    CHECK(source->getTreeModel()->getRoot()->addChild(sourceChild));
    const EString pathStr = filePath.u8string();
    CHECK(source->saveToFile(pathStr));

    // 目标文档 treeModel 被置空: save 失败, read 成功后补建模型
    EDocumentPtr target(new EDocument());
    target->setTreeModel(EModelPtr());
    CHECK(target->getTreeModel() == nullptr);
    CHECK(!target->saveToFile(pathStr));

    CHECK(target->readFromFile(pathStr));
    EModelPtr model = target->getTreeModel();
    CHECK(model != nullptr);
    if (model != nullptr)
    {
        ENodePtr root = model->getRoot();
        CHECK(root != nullptr);
        if (root != nullptr)
        {
            CHECK(root->getModel() == model.get());
            CHECK(allNodesBelongToModel(root, model.get()));
            CHECK(root->getChildCount() == 1);
            CHECK(root->getChild(0)->getName() == "NullModelChild");
        }
    }

    fs::remove(filePath, ec);
}

void testDocumentSaveReadFailures()
{
    std::error_code ec;
    const fs::path emptyFilePath = tempPath("eeditor_document_empty_test.bin");
    const fs::path corruptPath = tempPath("eeditor_document_corrupt_test.bin");
    const fs::path missingPath = tempPath("eeditor_document_missing_test.bin");
    fs::remove(emptyFilePath, ec);
    fs::remove(corruptPath, ec);
    fs::remove(missingPath, ec);

    EDocumentPtr document(new EDocument());
    EModelPtr model = document->getTreeModel();
    ENodePtr root = model->getRoot();
    CHECK(root != nullptr);
    if (root == nullptr)
    {
        return;
    }
    ENodePtr child(new ENode());
    child->setName("KeepMe");
    CHECK(root->addChild(child));

    // 保存失败: 空路径、不存在的目录
    const fs::path badPath = fs::temp_directory_path()
        / "eeditor_no_such_dir_for_document" / "doc.bin";
    CHECK(!document->saveToFile(badPath.u8string()));
    CHECK(!document->saveToFile(EString()));

    // 读取失败: 空路径
    CHECK(!document->readFromFile(EString()));
    CHECK(model->getRoot().get() == root.get());

    // 读取失败: 文件不存在
    CHECK(!document->readFromFile(missingPath.u8string()));
    CHECK(model->getRoot().get() == root.get());
    CHECK(child->getModel() == model.get());
    CHECK(root->getChildCount() == 1);

    // 读取失败: 空文件
    {
        std::ofstream out(emptyFilePath, std::ios::binary | std::ios::trunc);
        out.close();
    }
    CHECK(!document->readFromFile(emptyFilePath.u8string()));
    CHECK(model->getRoot().get() == root.get());

    // 读取失败: 内容损坏
    {
        std::ofstream out(corruptPath, std::ios::binary | std::ios::trunc);
        const char garbage[] = "not a valid document";
        out.write(garbage, static_cast<std::streamsize>(sizeof(garbage) - 1));
        out.close();
    }
    CHECK(!document->readFromFile(corruptPath.u8string()));
    CHECK(model->getRoot().get() == root.get());
    CHECK(model->getRoot()->getChildCount() == 1);
    CHECK(model->getRoot()->getChild(0)->getName() == "KeepMe");

    fs::remove(emptyFilePath, ec);
    fs::remove(corruptPath, ec);
    fs::remove(missingPath, ec);
}

void testDocumentSaveReadWithRegisteredType()
{
    // 依赖 tests_main 中先执行的 testPluginLoader(): 已注册 ENodeDemo 类型。
    EManager* manager = EManager::instance();
    ENodePtr demo = manager != nullptr ? manager->newNode("ENodeDemo") : nullptr;
    CHECK(demo != nullptr);
    if (demo == nullptr)
    {
        return;
    }

    std::error_code ec;
    const fs::path filePath = tempPath("eeditor_document_enodedemo_test.bin");
    fs::remove(filePath, ec);

    EDocumentPtr document(new EDocument());
    ENodePtr root = document->getTreeModel()->getRoot();
    CHECK(root != nullptr);
    if (root == nullptr)
    {
        return;
    }

    demo->setName("DocENodeDemo");
    CHECK(root->addChild(demo));
    ENodeMetaPtr demoMeta = demo->getOrCreatMeta();
    ENodeMetaPropertyPtr intProp = demoMeta->getProperty("ui_testInt");
    CHECK(intProp != nullptr);
    if (intProp != nullptr)
    {
        intProp->setPropertyValue(EVariant(123));
    }
    ENodeMetaPropertyPtr variantProp = demoMeta->getProperty("ui_testVariant");
    CHECK(variantProp != nullptr);
    if (variantProp != nullptr)
    {
        variantProp->setPropertyValue(EVariant(EString("doc variant")));
    }

    const EString pathStr = filePath.u8string();
    CHECK(document->saveToFile(pathStr));

    EDocumentPtr loaded(new EDocument());
    CHECK(loaded->readFromFile(pathStr));
    EModelPtr loadedModel = loaded->getTreeModel();
    ENodePtr loadedRoot = loadedModel != nullptr ? loadedModel->getRoot()
                                                 : ENodePtr();
    CHECK(loadedRoot != nullptr);
    if (loadedRoot == nullptr)
    {
        fs::remove(filePath, ec);
        return;
    }
    CHECK(loadedRoot->getChildCount() == 1);
    ENodePtr loadedDemo = loadedRoot->getChild(0);
    CHECK(loadedDemo != nullptr);
    if (loadedDemo != nullptr)
    {
        CHECK(loadedDemo->getOrCreatMeta()->getClassName() == "ENodeDemo");
        CHECK(loadedDemo->getName() == "DocENodeDemo");
        CHECK(loadedDemo->getModel() == loadedModel.get());

        ENodeMetaPtr meta = loadedDemo->getOrCreatMeta();
        ENodeMetaPropertyPtr loadedInt = meta->getProperty("ui_testInt");
        CHECK(loadedInt != nullptr);
        if (loadedInt != nullptr)
        {
            EVariant value;
            loadedInt->getPropertyValue(value);
            CHECK(value.m_type == EVariant::INT);
            CHECK(value.to_int() == 123);
        }
        ENodeMetaPropertyPtr loadedVariant =
            meta->getProperty("ui_testVariant");
        CHECK(loadedVariant != nullptr);
        if (loadedVariant != nullptr)
        {
            EVariant value;
            loadedVariant->getPropertyValue(value);
            CHECK(value.m_type == EVariant::STRING);
            CHECK(value.to_EString() == "doc variant");
        }
    }

    fs::remove(filePath, ec);
}

} // namespace

void testDocument()
{
    testDocumentConstructorAndTreeModel();
    testDocumentSaveReadRoundTrip();
    testDocumentReadClearsSelection();
    testDocumentReadCreatesModelWhenMissing();
    testDocumentSaveReadFailures();
    testDocumentSaveReadWithRegisteredType();
}
