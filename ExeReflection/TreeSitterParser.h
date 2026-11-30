#ifndef H_TREE_SITTER_PARSER
#define H_TREE_SITTER_PARSER

#include <CppInfo.h>

#include <string>
#include <vector>

namespace tsref
{

struct Result
{
    CppInfo::CppCollectionPtr collection;
    EStringList warnings;
    EStringList errors;
};

/**解析一个头文件 → CppInfo::CppCollection(tree-sitter 后端)。
 *  indexRoots: 项目头索引根(递归扫描 .h/.hpp 建类/父类表)。
 *  classNameFilter: 空 = 取文件中最后一个类。*/
Result collectFile(const std::string& filePath,
                   const std::vector<std::string>& indexRoots,
                   const std::string& classNameFilter = "");

/**打印 tree-sitter S-表达式(调试宏/注释关联用)。*/
std::string dumpAst(const std::string& filePath);

/**CppCollection → 稳定 JSON 快照(字段级对比用)。*/
std::string collectionToJson(CppInfo::CppCollectionPtr coll);

} // namespace tsref

#endif // H_TREE_SITTER_PARSER
