#include "TreeSitterParser.h"

#include <tree_sitter/api.h>
#include <tree_sitter_cpp.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <system_error>

namespace tsref
{
namespace
{

// ===== 基础工具 =====

struct MacroToken
{
    std::size_t b = 0;
    std::size_t e = 0;
    std::string text;
};

bool isIdentStart(char c)
{
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool isIdentChar(char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

std::vector<MacroToken> tokenizeIdentifiers(const std::string& src)
{
    std::vector<MacroToken> tokens;
    const std::size_t n = src.size();
    for (std::size_t i = 0; i < n;)
    {
        const char c = src[i];
        if (c == '/' && i + 1 < n && src[i + 1] == '/')
        {
            i += 2;
            while (i < n && src[i] != '\n') ++i;
            continue;
        }
        if (c == '/' && i + 1 < n && src[i + 1] == '*')
        {
            i += 2;
            while (i + 1 < n && !(src[i] == '*' && src[i + 1] == '/')) ++i;
            i += 2;
            continue;
        }
        if (c == '"' || c == '\'')
        {
            const char quote = c;
            ++i;
            while (i < n)
            {
                if (src[i] == '\\') { i += 2; continue; }
                if (src[i] == quote) { ++i; break; }
                ++i;
            }
            continue;
        }
        if (isIdentStart(c))
        {
            MacroToken t;
            t.b = i;
            while (i < n && isIdentChar(src[i])) ++i;
            t.e = i;
            t.text = src.substr(t.b, t.e - t.b);
            tokens.push_back(std::move(t));
            continue;
        }
        ++i;
    }
    return tokens;
}

std::size_t nextNonSpace(const std::string& src, std::size_t pos)
{
    while (pos < src.size())
    {
        if (std::isspace(static_cast<unsigned char>(src[pos]))) { ++pos; continue; }
        if (pos + 1 < src.size() && src[pos] == '/' && src[pos + 1] == '/')
        {
            pos += 2;
            while (pos < src.size() && src[pos] != '\n') ++pos;
            continue;
        }
        if (pos + 1 < src.size() && src[pos] == '/' && src[pos + 1] == '*')
        {
            pos += 2;
            while (pos + 1 < src.size() && !(src[pos] == '*' && src[pos + 1] == '/')) ++pos;
            pos += 2;
            continue;
        }
        break;
    }
    return pos;
}

bool isDecorKeyword(const std::string& s)
{
    return s == "final" || s == "sealed" || s == "alignas" || s == "__declspec";
}

/**导出宏不是 C++ 语法(class DLL_X Foo)。解析前把宏 token 等长抹成空格,
 *  字节偏移不变, 名字/类型/注释仍按原文取。*/
std::string prepareParseText(const std::string& src)
{
    const std::vector<MacroToken> tokens = tokenizeIdentifiers(src);
    std::string out = src;
    for (std::size_t i = 0; i + 2 < tokens.size(); ++i)
    {
        const std::string& kw = tokens[i].text;
        if (kw != "class" && kw != "struct" && kw != "enum") continue;
        const MacroToken& t1 = tokens[i + 1];
        const MacroToken& t2 = tokens[i + 2];
        if (isDecorKeyword(t1.text) || isDecorKeyword(t2.text)) continue;
        // 宏与类名之间只能隔空白(排除 "class Foo : Bar" 里的 Foo)
        if (nextNonSpace(src, t1.e) != t2.b) continue;
        std::size_t after = nextNonSpace(src, t2.e);
        if (after < src.size() && (src[after] == ':' || src[after] == '{' || src[after] == ';'))
        {
            for (std::size_t k = t1.b; k < t1.e; ++k) out[k] = ' ';
            continue;
        }
        // class DLL_X Foo final : ...
        if (i + 3 < tokens.size() && (tokens[i + 3].text == "final" || tokens[i + 3].text == "sealed"))
        {
            const std::size_t p = nextNonSpace(src, tokens[i + 3].e);
            if (p < src.size() && (src[p] == ':' || src[p] == '{' || src[p] == ';'))
                for (std::size_t k = t1.b; k < t1.e; ++k) out[k] = ' ';
        }
    }
    return out;
}

std::string replaceAll(std::string text, const std::string& from, const std::string& to)
{
    if (from.empty()) return text;
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos)
    {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
    return text;
}

std::vector<std::string> splitLines(const std::string& text)
{
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text)
    {
        if (c == '\n')
        {
            lines.push_back(cur);
            cur.clear();
        }
        else
        {
            cur += c;
        }
    }
    lines.push_back(cur);
    return lines;
}

std::string collapseSpaces(const std::string& s)
{
    std::string out;
    out.reserve(s.size());
    bool prevSpace = false;
    for (char c : s)
    {
        if (c == ' ')
        {
            if (prevSpace) continue;
            prevSpace = true;
        }
        else
        {
            prevSpace = false;
        }
        out += c;
    }
    return out;
}

std::string trim(const std::string& s)
{
    const std::size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    const std::size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::string commentTextToLines(const std::string& text)
{
    std::string joined;
    for (const std::string& lineRaw : splitLines(text))
    {
        const std::string line = collapseSpaces(lineRaw);
        const std::size_t b = line.find_first_not_of(' ');
        if (b == std::string::npos) continue;
        const std::size_t e = line.find_last_not_of(' ');
        if (!joined.empty()) joined += '\n';
        joined += line.substr(b, e - b + 1);
    }
    return joined;
}

// ===== 注释解析(与 LibReflection/ClangFunction.cpp:66-170 同规则) =====

struct CommentParseResult
{
    std::string descZh;
    std::string descEN;
    std::string nameCN;
    bool ifReadOnly = false;
};

/**去掉注释标记, 保留正文行(供 brief 提取/文本).*/
std::string stripCommentMarkers(std::string text)
{
    text = replaceAll(text, "\r", "");
    text = replaceAll(text, "///<", "");
    text = replaceAll(text, "//!<", "");
    text = replaceAll(text, "/**<", "");
    text = replaceAll(text, "/*!<", "");
    text = replaceAll(text, "///", "");
    text = replaceAll(text, "//!", "");
    text = replaceAll(text, "/*!", "");
    text = replaceAll(text, "//", "");
    text = replaceAll(text, "/*", "");
    text = replaceAll(text, "*/", "");
    text = replaceAll(text, "*", "");
    return text;
}

CommentParseResult parseComment(const std::string& rawComment)
{
    CommentParseResult result;
    std::string text = rawComment;
    result.ifReadOnly = (text.find("@editable false") != std::string::npos)
                     || (text.find("\\editable false") != std::string::npos);

    text = replaceAll(text, "@editable false", "");
    text = replaceAll(text, "@editable true", "");
    text = replaceAll(text, "\\editable false", "");
    text = replaceAll(text, "\\editable true", "");
    text = stripCommentMarkers(text);

    // \nameCN <中文显示名>: 整行命令(取首个); 从描述中剔除
    std::string kept;
    bool first = true;
    for (const std::string& lineRaw : splitLines(text))
    {
        const std::string line = collapseSpaces(lineRaw);
        const std::size_t b = line.find_first_not_of(' ');
        if (b != std::string::npos && line.compare(b, 7, "\\nameCN") == 0)
        {
            if (result.nameCN.empty())
            {
                const std::size_t t = line.find_first_not_of(' ', b + 7);
                if (t != std::string::npos) result.nameCN = line.substr(t);
            }
            continue;
        }
        if (!first) kept += '\n';
        kept += line;
        first = false;
    }
    text = kept;

    const std::string kEn = "\\~english";
    const std::string kZh = "\\~chinese";
    const std::size_t posEn = text.find(kEn);
    const std::size_t posZh = text.find(kZh);

    std::string zhPart;
    std::string enPart;
    if (posEn != std::string::npos && posZh != std::string::npos && posZh < posEn)
    {
        zhPart = text.substr(posZh + kZh.size(), posEn - (posZh + kZh.size()));
        enPart = text.substr(posEn + kEn.size());
    }
    else if (posEn != std::string::npos)
    {
        zhPart = text.substr(0, posEn);
        enPart = text.substr(posEn + kEn.size());
    }
    else if (posZh != std::string::npos)
    {
        zhPart = text.substr(posZh + kZh.size());
    }
    else
    {
        zhPart = text;
    }

    zhPart = replaceAll(zhPart, "\\brief", "");
    enPart = replaceAll(enPart, "\\brief", "");
    result.descZh = commentTextToLines(zhPart);
    result.descEN = commentTextToLines(enPart);
    return result;
}

/**去掉注释起止符/行首装饰 '*', 保留正文与行内 **; 空行保留(段落边界)。
 *  clang_Cursor_getBriefCommentText 不像属性注释那样吞掉 '*', 类描述需保留 markdown。*/
std::string cleanCommentLines(const std::string& rawComment)
{
    std::string out;
    bool first = true;
    for (std::string line : splitLines(rawComment))
    {
        line = trim(line);
        if (line.rfind("///<", 0) == 0) line = trim(line.substr(4));
        else if (line.rfind("//!<", 0) == 0) line = trim(line.substr(4));
        else if (line.rfind("///", 0) == 0) line = trim(line.substr(3));
        else if (line.rfind("//!", 0) == 0) line = trim(line.substr(3));
        else if (line.rfind("//", 0) == 0) line = trim(line.substr(2));
        if (line.rfind("/**<", 0) == 0) line = trim(line.substr(4));
        else if (line.rfind("/*!<", 0) == 0) line = trim(line.substr(4));
        else if (line.rfind("/**", 0) == 0) line = trim(line.substr(3));
        else if (line.rfind("/*!", 0) == 0) line = trim(line.substr(3));
        else if (line.rfind("/*", 0) == 0) line = trim(line.substr(2));
        if (line.size() >= 2 && line.compare(line.size() - 2, 2, "*/") == 0)
            line = trim(line.substr(0, line.size() - 2));
        if (!line.empty() && line[0] == '*' && (line.size() == 1 || line[1] == ' '))
            line = trim(line.substr(1));
        if (!first) out += '\n';
        out += line;
        first = false;
    }
    return out;
}

/**类描述: 模拟 clang_Cursor_getBriefCommentText —— 去 \brief 标记后的首段
 *  (到空行为止, 语言分段命令 \~english 等按普通文本保留)。*/
std::string briefFromComment(const std::string& rawComment)
{
    if (rawComment.empty()) return {};
    const std::string stripped = cleanCommentLines(rawComment);
    std::vector<std::string> lines;
    for (const std::string& l : splitLines(stripped))
        lines.push_back(trim(collapseSpaces(l)));

    std::size_t i = 0;
    while (i < lines.size() && lines[i].empty()) ++i;

    std::string out;
    for (; i < lines.size() && !lines[i].empty(); ++i)
    {
        std::string l = lines[i];
        l = replaceAll(l, "\\brief", "");
        l = replaceAll(l, "@brief", "");
        l = trim(collapseSpaces(l));
        if (l.empty()) continue;
        if (!out.empty()) out += ' ';
        out += l;
    }
    return out;
}

// ===== tree-sitter 帮助 =====

std::string nodeText(TSNode node, const std::string& src)
{
    if (ts_node_is_null(node)) return {};
    const uint32_t b = ts_node_start_byte(node);
    const uint32_t e = ts_node_end_byte(node);
    if (b > e || e > src.size()) return {};
    return src.substr(b, e - b);
}

std::string nodeType(TSNode node)
{
    return ts_node_is_null(node) ? std::string() : std::string(ts_node_type(node));
}

TSNode field(TSNode node, const char* name)
{
    return ts_node_child_by_field_name(node, name, (uint32_t)std::strlen(name));
}

std::vector<TSNode> namedChildren(TSNode node)
{
    std::vector<TSNode> out;
    const uint32_t n = ts_node_named_child_count(node);
    out.reserve(n);
    for (uint32_t i = 0; i < n; ++i) out.push_back(ts_node_named_child(node, i));
    return out;
}

bool isTypeNameNode(const std::string& t)
{
    return t == "type_identifier" || t == "qualified_identifier"
        || t == "primitive_type" || t == "template_type"
        || t == "namespace_identifier";
}

/**源码位置行号(0 基).*/
std::size_t lineOf(const std::string& src, uint32_t byte)
{
    std::size_t line = 0;
    for (uint32_t i = 0; i < byte && i < src.size(); ++i)
        if (src[i] == '\n') ++line;
    return line;
}

// 类型拼写: 源码 token → 接近 clang_getTypeSpelling 的格式(如 "const bool &")。
std::string spellType(const std::string& raw)
{
    std::string s = collapseSpaces(trim(raw));
    if (s.empty()) return s;
    s = replaceAll(s, " ,", ",");
    s = replaceAll(s, " :: ", "::");
    s = replaceAll(s, ":: ", "::");
    s = replaceAll(s, " ::", "::");
    s = replaceAll(s, " <", "<");
    s = replaceAll(s, "< ", "<");
    s = replaceAll(s, " >", ">");
    s = replaceAll(s, "> ", ">");
    s = replaceAll(s, ",", ", ");
    s = replaceAll(s, "  ", " ");

    // &/*: clang 在类型拼写里是前置一个空格("const bool &"), 其后不再有空格
    std::string spaced;
    spaced.reserve(s.size() + 4);
    for (std::size_t i = 0; i < s.size(); ++i)
    {
        const char c = s[i];
        if (c == '&' || c == '*')
        {
            if (!spaced.empty() && spaced.back() != ' '
                && spaced.back() != '*' && spaced.back() != '&')
                spaced += ' ';
            spaced += c;
            while (i + 1 < s.size() && s[i + 1] == ' ') ++i;
            continue;
        }
        spaced += c;
    }
    return trim(spaced);
}

// ===== 项目类索引(父类闭包用) =====

struct IndexEntry
{
    std::vector<std::string> bases;
    std::set<std::string> pureMethods;         ///< 本类声明的纯虚方法名
    std::set<std::string> implementedMethods;  ///< 本类声明的非纯方法名(近似覆盖判据)
    bool declaresPureVirtual = false;
    bool hasBody = false;
};

std::string qualifiedName(TSNode node, const std::string& src)
{
    TSNode nameNode = field(node, "name");
    std::string name = nodeText(nameNode, src);
    if (name.empty()) return name;

    for (TSNode p = ts_node_parent(node); !ts_node_is_null(p); p = ts_node_parent(p))
    {
        const std::string t = nodeType(p);
        if (t == "namespace_definition" || t == "class_specifier" || t == "struct_specifier")
        {
            const std::string pn = nodeText(field(p, "name"), src);
            if (!pn.empty()) name = pn + "::" + name;
        }
    }
    return name;
}

void collectClassIndex(TSNode node, const std::string& src,
                       std::map<std::string, IndexEntry>& index)
{
    const std::string t = nodeType(node);
    if (t == "class_specifier" || t == "struct_specifier")
    {
        IndexEntry entry;
        for (TSNode child : namedChildren(node))
        {
            if (nodeType(child) == "base_class_clause")
            {
                for (TSNode baseChild : namedChildren(child))
                {
                    const std::string bt = nodeType(baseChild);
                    if (bt == "access_specifier") continue;
                    if (isTypeNameNode(bt))
                    {
                        const std::string btText = trim(nodeText(baseChild, src));
                        if (!btText.empty()) entry.bases.push_back(btText);
                    }
                }
            }
            else if (nodeType(child) == "field_declaration_list")
            {
                for (TSNode member : namedChildren(child))
                {
                    const std::string mt = nodeType(member);
                    if (mt != "declaration" && mt != "field_declaration"
                        && mt != "function_definition")
                        continue;
                    const TSNode declr = field(member, "declarator");
                    const bool isFn = nodeType(declr) == "function_declarator";
                    const std::string methodName =
                        isFn ? trim(nodeText(field(declr, "declarator"), src)) : std::string();
                    bool pure = false;
                    for (TSNode c : namedChildren(member))
                        if (nodeType(c) == "pure_virtual_clause") pure = true;
                    // 语法里 `void f() = 0;` 的 "= 0" 落在 default_value, 不是 pure_virtual_clause
                    if (isFn && !pure
                        && trim(nodeText(field(member, "default_value"), src)) == "0")
                        pure = true;
                    if (pure) entry.declaresPureVirtual = true;
                    if (isFn && !methodName.empty())
                    {
                        if (pure) entry.pureMethods.insert(methodName);
                        else entry.implementedMethods.insert(methodName);
                    }
                }
            }
        }
        const std::string name = qualifiedName(node, src);
        if (!name.empty())
        {
            entry.hasBody = !ts_node_is_null(field(node, "body"));
            const auto existing = index.find(name);
            // 前向声明(class Foo;)不得覆盖真实定义
            if (existing == index.end()
                || (entry.hasBody && !existing->second.hasBody)
                || (entry.hasBody && existing->second.hasBody))
            {
                index[name] = entry;
            }
        }
    }

    for (TSNode child : namedChildren(node))
        collectClassIndex(child, src, index);
}

/**推导类(含基类)仍未实现的纯虚方法名集合 —— 本类非纯方法视为覆盖。*/
void collectRemainingPure(const std::string& name,
                          const std::map<std::string, IndexEntry>& index,
                          std::map<std::string, std::set<std::string>>& memo,
                          std::set<std::string>& visiting,
                          std::set<std::string>& out)
{
    const auto hit = memo.find(name);
    if (hit != memo.end())
    {
        out.insert(hit->second.begin(), hit->second.end());
        return;
    }
    const auto it = index.find(name);
    if (it == index.end()) return;
    if (!visiting.insert(name).second) return;

    std::set<std::string> remaining;
    for (const std::string& base : it->second.bases)
    {
        std::set<std::string> baseRemaining;
        collectRemainingPure(base, index, memo, visiting, baseRemaining);
        remaining.insert(baseRemaining.begin(), baseRemaining.end());
    }
    remaining.insert(it->second.pureMethods.begin(), it->second.pureMethods.end());
    for (const std::string& m : it->second.implementedMethods) remaining.erase(m);

    visiting.erase(name);
    memo[name] = remaining;
    out.insert(remaining.begin(), remaining.end());
}

bool classAbstract(const std::string& name, const std::map<std::string, IndexEntry>& index)
{
    std::map<std::string, std::set<std::string>> memo;
    std::set<std::string> visiting;
    std::set<std::string> remaining;
    collectRemainingPure(name, index, memo, visiting, remaining);
    return !remaining.empty();
}

void collectParents(const std::string& name, const std::map<std::string, IndexEntry>& index,
                    std::set<std::string>& out, std::set<std::string>& visited)
{
    const auto it = index.find(name);
    if (it == index.end()) return;
    for (const std::string& base : it->second.bases)
    {
        if (!out.insert(base).second) continue;
        if (visited.insert(base).second)
            collectParents(base, index, out, visited);
    }
}

/**跨头索引(进程内缓存: compare 一次跑多个头文件只扫一遍)。*/
const std::map<std::string, IndexEntry>& projectIndex(const std::vector<std::string>& roots)
{
    static std::map<std::string, std::map<std::string, IndexEntry>> cache;
    std::string key;
    for (const std::string& r : roots)
    {
        key += r;
        key += ';';
    }
    const auto hit = cache.find(key);
    if (hit != cache.end()) return hit->second;

    std::map<std::string, IndexEntry> index;
    TSParser* parser = ts_parser_new();
    if (parser && ts_parser_set_language(parser, tree_sitter_cpp()))
    {
        for (const std::string& root : roots)
        {
            std::error_code ec;
            if (!std::filesystem::exists(root, ec)) continue;
            for (std::filesystem::recursive_directory_iterator it(root, ec), end;
                 !ec && it != end; it.increment(ec))
            {
                std::error_code fec;
                if (!it->is_regular_file(fec)) continue;
                const std::string ext = it->path().extension().string();
                if (ext != ".h" && ext != ".hpp") continue;
                std::ifstream f(it->path(), std::ios::binary);
                if (!f) continue;
                std::ostringstream fs;
                fs << f.rdbuf();
                const std::string text = fs.str();
                const std::string prepared = prepareParseText(text);
                TSTree* t = ts_parser_parse_string(parser, nullptr, prepared.data(),
                                                   (uint32_t)prepared.size());
                if (!t) continue;
                collectClassIndex(ts_tree_root_node(t), text, index);
                ts_tree_delete(t);
            }
        }
    }
    if (parser) ts_parser_delete(parser);
    return cache[key] = std::move(index);
}

// ===== 注释关联 =====

struct CommentRec
{
    TSNode node;
    uint32_t b = 0;
    uint32_t e = 0;
    std::size_t line = 0;
    std::string text;
};

bool isDocComment(const std::string& t)
{
    return t.rfind("/**", 0) == 0 || t.rfind("/*!", 0) == 0
        || t.rfind("///", 0) == 0 || t.rfind("//!", 0) == 0;
}

bool isTrailingDocComment(const std::string& t)
{
    return t.rfind("///<", 0) == 0 || t.rfind("//!<", 0) == 0
        || t.rfind("/**<", 0) == 0 || t.rfind("/*!<", 0) == 0;
}

void collectComments(TSNode node, const std::string& src, std::vector<CommentRec>& out)
{
    if (nodeType(node) == "comment")
    {
        CommentRec rec;
        rec.node = node;
        rec.b = ts_node_start_byte(node);
        rec.e = ts_node_end_byte(node);
        rec.line = lineOf(src, rec.b);
        rec.text = nodeText(node, src);
        out.push_back(rec);
        return;
    }
    for (TSNode child : namedChildren(node))
        collectComments(child, src, out);
}

/**声明的前导文档注释: 两者之间只有空白, 取最近一个非尾随 doc comment。*/
const CommentRec* leadingComment(const std::vector<CommentRec>& comments,
                                 const std::string& src, uint32_t declStart)
{
    const CommentRec* best = nullptr;
    for (const CommentRec& c : comments)
    {
        if (c.e > declStart) continue;
        if (isTrailingDocComment(c.text)) continue;   // 上一成员的 ///< 不算本成员前导
        if (!best || c.e > best->e) best = &c;
    }
    if (!best) return nullptr;
    // 注释与声明之间必须只有空白
    for (uint32_t i = best->e; i < declStart && i < src.size(); ++i)
    {
        const char c = src[i];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') return nullptr;
    }
    return best;
}

const CommentRec* trailingComment(const std::vector<CommentRec>& comments, uint32_t declEnd,
                                  std::size_t declEndLine)
{
    for (const CommentRec& c : comments)
    {
        if (c.b < declEnd) continue;
        if (c.line != declEndLine) continue;
        if (isTrailingDocComment(c.text)) return &c;
        return nullptr;
    }
    return nullptr;
}

// ===== AST 收集 =====

struct WalkCtx
{
    const std::string& src;
    const std::map<std::string, IndexEntry>& index;
    const std::vector<CommentRec>& comments;
    Result& result;
    /**前向声明(class Foo;)上的文档注释: clang 在定义 cursor 上也能取到, 这里做回退。*/
    std::map<std::string, std::string> forwardComments;
};

CppInfo::AccessLevel accessFromText(const std::string& t)
{
    if (t.rfind("public", 0) == 0) return CppInfo::AccessPublic;
    if (t.rfind("protected", 0) == 0) return CppInfo::AccessProtected;
    return CppInfo::AccessPrivate;
}

void fillMemberComment(const WalkCtx& ctx, TSNode decl, CppInfo::Variable* var,
                       CppInfo::Function* fun)
{
    const uint32_t b = ts_node_start_byte(decl);
    const uint32_t e = ts_node_end_byte(decl);
    const std::size_t endLine = lineOf(ctx.src, e);
    const CommentRec* c = leadingComment(ctx.comments, ctx.src, b);
    if (!c) c = trailingComment(ctx.comments, e, endLine);
    if (!c || !isDocComment(c->text)) return;

    const CommentParseResult info = parseComment(c->text);
    if (var)
    {
        var->description = info.descZh;
        var->descriptionEN = info.descEN;
        var->nameCN = info.nameCN;
        if (info.ifReadOnly) var->ifReadOnly = true;
    }
    if (fun)
    {
        fun->description = info.descZh;
        fun->descriptionEN = info.descEN;
        fun->nameCN = info.nameCN;
    }
}

/**声明符内层子节点(reference_declarator 在 grammar 里没有 declarator 字段)。*/
TSNode innerDeclarator(TSNode decl)
{
    const TSNode d = field(decl, "declarator");
    if (!ts_node_is_null(d)) return d;
    const std::string t = nodeType(decl);
    if (t == "reference_declarator" || t == "reference_field_declarator"
        || t == "reference_type_declarator")
    {
        for (TSNode c : namedChildren(decl))
            if (nodeType(c) != "type_qualifier") return c;
    }
    return TSNode{};
}

/**声明符最内层的名字节点(标识符/析构名/操作符名/template 名)。*/
TSNode declaratorNameNode(TSNode decl)
{
    TSNode cur = decl;
    for (int i = 0; i < 16 && !ts_node_is_null(cur); ++i)
    {
        const std::string t = nodeType(cur);
        if (t == "identifier" || t == "field_identifier" || t == "type_identifier"
            || t == "destructor_name" || t == "operator_name"
            || t == "operator_cast" || t == "literal_operator_name")
            return cur;
        if (t == "qualified_identifier")
        {
            const TSNode n = field(cur, "name");
            return ts_node_is_null(n) ? cur : n;
        }
        if (t == "template_function" || t == "template_method" || t == "template_type")
        {
            const TSNode n = field(cur, "name");
            if (!ts_node_is_null(n)) { cur = n; continue; }
            return cur;
        }
        const TSNode d = innerDeclarator(cur);
        if (ts_node_is_null(d)) return cur;
        cur = d;
    }
    return cur;
}

/**声明说明符里的类型文本(含 const 等限定符; 跳过 static/virtual/属性)。
 *  tree-sitter 把 const 解析成独立的 type_qualifier 兄弟节点, 不在 type 字段里。*/
std::string declarationTypeText(TSNode decl, const std::string& src)
{
    std::string text;
    const uint32_t n = ts_node_child_count(decl);
    for (uint32_t i = 0; i < n; ++i)
    {
        const TSNode child = ts_node_child(decl, i);
        const char* fn = ts_node_field_name_for_child(decl, i);
        if (fn && std::strcmp(fn, "declarator") == 0) break;
        const std::string t = nodeType(child);
        if (t == "type_qualifier" || t == "primitive_type" || t == "type_identifier"
            || t == "qualified_identifier" || t == "template_type"
            || t == "sized_type_specifier" || t == "decltype"
            || t == "placeholder_type_specifier")
        {
            if (!text.empty()) text += ' ';
            text += trim(nodeText(child, src));
        }
    }
    return text;
}

std::string declaratorName(TSNode decl, const std::string& src)
{
    if (ts_node_is_null(decl)) return {};
    const TSNode nameNode = declaratorNameNode(decl);
    if (ts_node_is_null(nameNode)) return {};
    const std::string text = trim(nodeText(nameNode, src));
    if (nodeType(nameNode) == "qualified_identifier")
    {
        const std::size_t pos = text.rfind("::");
        return pos == std::string::npos ? text : text.substr(pos + 2);
    }
    return text;
}

/**声明符中名字前后的缀:* / & / [3] / (*)(int) → 拼回 clang 风格类型拼写。*/
struct TypeAffixes
{
    std::string prefix;
    std::string suffix;
};

std::string squeezeAffix(const std::string& s)
{
    std::string a = collapseSpaces(trim(s));
    a = replaceAll(a, " *", "*");
    a = replaceAll(a, "* ", "*");
    a = replaceAll(a, " &", "&");
    a = replaceAll(a, "& ", "&");
    return a;
}

TypeAffixes declaratorAffixes(TSNode declRoot, const std::string& src)
{
    TypeAffixes affixes;
    TSNode cur = declRoot;
    while (nodeType(cur) == "init_declarator") cur = field(cur, "declarator");
    const TSNode nameNode = declaratorNameNode(cur);
    if (ts_node_is_null(cur) || ts_node_is_null(nameNode)) return affixes;
    const uint32_t cs = ts_node_start_byte(cur);
    const uint32_t ns = ts_node_start_byte(nameNode);
    const uint32_t ne = ts_node_end_byte(nameNode);
    const uint32_t ce = ts_node_end_byte(cur);
    if (ns >= cs && ne >= ns && ce >= ne && ce <= src.size())
    {
        affixes.prefix = squeezeAffix(src.substr(cs, ns - cs));
        affixes.suffix = trim(src.substr(ne, ce - ne));
    }
    return affixes;
}

std::string applyTypeAffixes(const std::string& base, const TypeAffixes& affixes)
{
    std::string type = base;
    if (!affixes.prefix.empty()) type += " " + affixes.prefix;
    if (!affixes.suffix.empty()) type += affixes.suffix;
    return type;
}

TSNode unwrapDeclarator(TSNode decl)
{
    TSNode cur = decl;
    for (int i = 0; i < 8 && !ts_node_is_null(cur); ++i)
    {
        const std::string t = nodeType(cur);
        if (t == "function_declarator") return cur;
        if (t == "pointer_declarator" || t == "reference_declarator"
            || t == "init_declarator")
        {
            cur = field(cur, "declarator");
            continue;
        }
        return TSNode{};
    }
    return TSNode{};
}

CppInfo::FunctionPtr makeFunction(WalkCtx& ctx, TSNode decl, TSNode fnDecl,
                                  const std::string& shortClassName, bool& isCtor,
                                  bool& isDtor)
{
    CppInfo::FunctionPtr fun(new CppInfo::Function);
    const std::string name = declaratorName(field(fnDecl, "declarator"), ctx.src);
    fun->name = name;
    isCtor = (name == shortClassName);
    isDtor = (!name.empty() && name[0] == '~'
              && name.substr(1) == shortClassName);
    if (isCtor || isDtor)
    {
        fun->returnType = "void";
    }
    else
    {
        // 返回类型: 基类型 + 函数声明符之外的前缀(如 "EString &")
        TypeAffixes affixes = declaratorAffixes(field(decl, "declarator"), ctx.src);
        affixes.suffix.clear();
        fun->returnType = applyTypeAffixes(
            spellType(declarationTypeText(decl, ctx.src)), affixes);
    }

    for (TSNode c : namedChildren(decl))
        if (nodeType(c) == "pure_virtual_clause")
            fun->ifPureVirtual = true;
    // `void f() = 0;` 在 tree-sitter-cpp 里是 default_value(0), 不是 pure_virtual_clause
    if (!fun->ifPureVirtual
        && trim(nodeText(field(decl, "default_value"), ctx.src)) == "0")
        fun->ifPureVirtual = true;

    const TSNode params = field(fnDecl, "parameters");
    for (TSNode p : namedChildren(params))
    {
        if (nodeType(p) != "parameter_declaration") continue;
        CppInfo::VariablePtr var(new CppInfo::Variable);
        const TSNode paramDecl = field(p, "declarator");
        var->name = declaratorName(paramDecl, ctx.src);
        var->typeName = applyTypeAffixes(
            spellType(declarationTypeText(p, ctx.src)),
            declaratorAffixes(paramDecl, ctx.src));
        fun->parameterList.push_back(var);
    }

    fillMemberComment(ctx, decl, nullptr, fun.get());
    return fun;
}

void collectEnumDecl(const WalkCtx& ctx, TSNode enumNode, CppInfo::ClassPtr& klass)
{
    CppInfo::EnumPtr e(new CppInfo::Enum);
    e->name = nodeText(field(enumNode, "name"), ctx.src);
    std::map<std::string, int> values;
    int nextValue = 0;
    for (TSNode bodyChild : namedChildren(enumNode))
    {
        if (nodeType(bodyChild) != "enumerator_list") continue;
        for (TSNode enumerator : namedChildren(bodyChild))
        {
            if (nodeType(enumerator) != "enumerator") continue;
            const std::string name = nodeText(field(enumerator, "name"), ctx.src);
            const std::string valueText = trim(nodeText(field(enumerator, "value"), ctx.src));
            if (!valueText.empty())
            {
                const char* start = valueText.c_str();
                char* end = nullptr;
                const long long v = std::strtoll(start, &end, 0);
                if (end && end != start) nextValue = static_cast<int>(v);
                else ctx.result.warnings.push_back("enum value not integer: " + valueText);
            }
            values[name] = nextValue++;
        }
    }
    for (const auto& kv : values)
    {
        e->typeList.push_back(kv.first);
        e->valueList.push_back(kv.second);
    }
    klass->enumList.push_back(e);
}

void countFieldDeclarators(TSNode fieldDecl, std::vector<TSNode>& declarators)
{
    const uint32_t n = ts_node_child_count(fieldDecl);
    for (uint32_t i = 0; i < n; ++i)
    {
        TSNode c = ts_node_child(fieldDecl, i);
        const char* fn = ts_node_field_name_for_child(fieldDecl, i);
        if (fn && std::strcmp(fn, "declarator") == 0)
            declarators.push_back(c);
    }
}

void collectClass(WalkCtx& ctx, TSNode classNode, CppInfo::ClassPtr klass)
{
    const std::string src = ctx.src;
    const std::string fullName = qualifiedName(classNode, src);
    klass->name = fullName;

    // 类描述: brief 优先, 否则原始注释(与 callBackFile 一致);
    // 定义前有前向声明(class Foo;)时 clang 也能取到其注释, 这里做回退
    std::string classCommentText;
    const CommentRec* classComment = leadingComment(ctx.comments, src, ts_node_start_byte(classNode));
    if (classComment && isDocComment(classComment->text))
        classCommentText = classComment->text;
    else
    {
        const auto fit = ctx.forwardComments.find(fullName);
        if (fit != ctx.forwardComments.end()) classCommentText = fit->second;
    }
    if (!classCommentText.empty())
    {
        const std::string brief = briefFromComment(classCommentText);
        klass->description = brief.empty() ? classCommentText : brief;
    }

    // 直接父类
    for (TSNode child : namedChildren(classNode))
    {
        if (nodeType(child) != "base_class_clause") continue;
        for (TSNode baseChild : namedChildren(child))
        {
            if (nodeType(baseChild) == "access_specifier") continue;
            if (isTypeNameNode(nodeType(baseChild)))
            {
                const std::string b = trim(nodeText(baseChild, src));
                if (!b.empty()) klass->parentNameList.push_back(b);
            }
        }
    }

    // 父类闭包 + 唯一化 + 字典序(ClangFunction.cpp:363-378, 692-704)
    std::set<std::string> closure;
    for (const std::string& direct : klass->parentNameList)
    {
        closure.insert(direct);
        std::set<std::string> visited;
        visited.insert(direct);
        collectParents(direct, ctx.index, closure, visited);
    }
    klass->parentNameList.assign(closure.begin(), closure.end());

    klass->ifPureVirtual = classAbstract(fullName, ctx.index);

    const std::size_t dot = fullName.rfind("::");
    const std::string shortName = (dot == std::string::npos) ? fullName : fullName.substr(dot + 2);

    TSNode body = field(classNode, "body");
    if (ts_node_is_null(body)) return;

    int memberIndex = 0;
    CppInfo::AccessLevel access = (nodeType(classNode) == "struct_specifier")
                                      ? CppInfo::AccessPublic
                                      : CppInfo::AccessPrivate;

    // 基类说明符也是 clang 访问到的直接子 cursor → 计入 index(与 callBackClass 一致)
    for (TSNode child : namedChildren(classNode))
    {
        if (nodeType(child) != "base_class_clause") continue;
        for (TSNode baseChild : namedChildren(child))
        {
            if (nodeType(baseChild) == "access_specifier") continue;
            if (isTypeNameNode(nodeType(baseChild))) ++memberIndex;
        }
    }

    for (TSNode member : namedChildren(body))
    {
        const std::string t = nodeType(member);
        if (t == "comment" || t.rfind("preproc_", 0) == 0) continue;

        if (t == "access_specifier")
        {
            ++memberIndex;
            access = accessFromText(nodeText(member, src));
            continue;
        }

        if (t == "field_declaration")
        {
            const TSNode declType = field(member, "type");
            if (nodeType(declType) == "enum_specifier")
            {
                ++memberIndex;   // clang: EnumDecl 一个 cursor
                collectEnumDecl(ctx, declType, klass);
                continue;
            }
            std::vector<TSNode> declarators;
            countFieldDeclarators(member, declarators);
            if (declarators.empty()) ++memberIndex;
            const std::string typeBase = spellType(declarationTypeText(member, src));
            for (TSNode d : declarators)
            {
                ++memberIndex;
                // 类内无函数体的方法声明在 tree-sitter 里也是 field_declaration
                const TSNode fnDecl = unwrapDeclarator(d);
                if (!ts_node_is_null(fnDecl))
                {
                    bool isCtor = false, isDtor = false;
                    auto fun = makeFunction(ctx, member, fnDecl, shortName, isCtor, isDtor);
                    if (access == CppInfo::AccessPublic)
                    {
                        if (isCtor) klass->constructorList.push_back(fun);
                        else if (isDtor) klass->destructorList.push_back(fun);
                        else { fun->index = memberIndex; klass->functionList.push_back(fun); }
                    }
                    continue;
                }

                TSNode nameNode = d;
                if (nodeType(d) == "init_declarator") nameNode = field(d, "declarator");
                CppInfo::VariablePtr var(new CppInfo::Variable);
                var->name = declaratorName(nameNode, src);
                var->typeName = applyTypeAffixes(typeBase, declaratorAffixes(d, src));
                var->accessLevel = access;
                var->index = memberIndex;
                fillMemberComment(ctx, member, var.get(), nullptr);
                klass->variableList.push_back(var);
            }
            continue;
        }

        if (t == "function_definition")
        {
            ++memberIndex;
            TSNode fnDecl = unwrapDeclarator(field(member, "declarator"));
            if (!ts_node_is_null(fnDecl))
            {
                bool isCtor = false, isDtor = false;
                auto fun = makeFunction(ctx, member, fnDecl, shortName, isCtor, isDtor);
                if (access == CppInfo::AccessPublic)
                {
                    if (isCtor) klass->constructorList.push_back(fun);
                    else if (isDtor) klass->destructorList.push_back(fun);
                    else { fun->index = memberIndex; klass->functionList.push_back(fun); }
                }
            }
            continue;
        }

        if (t == "declaration")
        {
            TSNode declRoot = field(member, "declarator");
            TSNode fnDecl = unwrapDeclarator(declRoot);
            if (!ts_node_is_null(fnDecl))
            {
                ++memberIndex;
                bool isCtor = false, isDtor = false;
                auto fun = makeFunction(ctx, member, fnDecl, shortName, isCtor, isDtor);
                if (access == CppInfo::AccessPublic)
                {
                    if (isCtor) klass->constructorList.push_back(fun);
                    else if (isDtor) klass->destructorList.push_back(fun);
                    else { fun->index = memberIndex; klass->functionList.push_back(fun); }
                }
                continue;
            }

            // 静态数据成员/普通声明: 每个 declarator 视作一个成员
            std::vector<TSNode> declarators;
            countFieldDeclarators(member, declarators);
            if (declarators.empty()) { ++memberIndex; continue; }
            const std::string typeBase = spellType(declarationTypeText(member, src));
            for (TSNode d : declarators)
            {
                ++memberIndex;
                TSNode nameNode = d;
                if (nodeType(d) == "init_declarator") nameNode = field(d, "declarator");
                CppInfo::VariablePtr var(new CppInfo::Variable);
                var->name = declaratorName(nameNode, src);
                var->typeName = applyTypeAffixes(typeBase, declaratorAffixes(d, src));
                var->accessLevel = access;
                var->index = memberIndex;
                fillMemberComment(ctx, member, var.get(), nullptr);
                klass->variableList.push_back(var);
            }
            continue;
        }

        if (t == "enum_specifier")
        {
            ++memberIndex;
            collectEnumDecl(ctx, member, klass);
            continue;
        }

        if (t == "class_specifier" || t == "struct_specifier")
        {
            ++memberIndex;   // 嵌套类: 本类只计一个 cursor, 不展开收集
            continue;
        }

        if (t == "template_declaration")
        {
            ctx.result.errors.push_back("template_declaration inside class is unsupported ("
                                        + fullName + ")");
            ++memberIndex;
            continue;
        }

        // 其余(static_assert/friend/using/typedef ...): 算一个成员位, 不产出
        ++memberIndex;
    }

    if (!klass->ifPureVirtual)
    {
        for (const auto& f : klass->functionList)
        {
            if (f->ifPureVirtual)
            {
                klass->ifPureVirtual = true;
                break;
            }
        }
    }
}

} // namespace

Result collectFile(const std::string& filePath,
                   const std::vector<std::string>& indexRoots,
                   const std::string& classNameFilter)
{
    Result result;
    result.collection = new CppInfo::CppCollection;

    std::ifstream in(std::filesystem::u8path(filePath), std::ios::binary);
    if (!in)
    {
        result.errors.push_back("cannot open: " + filePath);
        return result;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string src = ss.str();

    TSParser* parser = ts_parser_new();
    if (!parser || !ts_parser_set_language(parser, tree_sitter_cpp()))
    {
        result.errors.push_back("tree-sitter language load failed");
        if (parser) ts_parser_delete(parser);
        return result;
    }
    const std::string prepared = prepareParseText(src);
    TSTree* tree = ts_parser_parse_string(parser, nullptr, prepared.data(),
                                          (uint32_t)prepared.size());
    if (!tree)
    {
        result.errors.push_back("parse failed: " + filePath);
        ts_parser_delete(parser);
        return result;
    }

    // 项目类索引: 父类闭包/抽象性(进程内缓存, compare 多文件只扫一遍)。
    // 目标文件自身的声明也要并入(clang TU 本就包含本源文件), 否则夹具/未在
    // index 根下的头会看不到同文件基类的纯虚与父类闭包。
    std::map<std::string, IndexEntry> index = projectIndex(indexRoots);
    collectClassIndex(ts_tree_root_node(tree), src, index);

    TSNode root = ts_tree_root_node(tree);
    std::vector<CommentRec> comments;
    collectComments(root, src, comments);
    std::sort(comments.begin(), comments.end(),
              [](const CommentRec& a, const CommentRec& b) { return a.b < b.b; });

    // 收集文件内全部类(与 clang 遍历顺序一致: 先序, 含嵌套)
    std::vector<TSNode> classes;
    std::function<void(TSNode)> walk = [&](TSNode node)
    {
        const std::string t = nodeType(node);
        if (t == "class_specifier" || t == "struct_specifier")
            classes.push_back(node);
        for (TSNode child : namedChildren(node))
            walk(child);
    };
    walk(root);

    if (classes.empty())
    {
        result.errors.push_back("no class found: " + filePath);
        ts_tree_delete(tree);
        ts_parser_delete(parser);
        return result;
    }

    WalkCtx ctx{src, index, comments, result};

    // 文件内全部类 → map/list(与 clang TU 内 mapClassPtr/listClassPtr 语义一致:
    // clang 对同名 cursor 是 map 覆盖, 故"前向声明 + 真实定义"保留后者)
    for (TSNode c : classes)
    {
        const std::string full = qualifiedName(c, src);
        if (!full.empty() && ts_node_is_null(field(c, "body")))
        {
            const CommentRec* fc = leadingComment(comments, src, ts_node_start_byte(c));
            if (fc && isDocComment(fc->text)) ctx.forwardComments[full] = fc->text;
        }
        CppInfo::ClassPtr klass(new CppInfo::Class);
        collectClass(ctx, c, klass);
        if (klass->name.empty()) continue;
        result.collection->mapClassPtr[klass->name] = klass;
        result.collection->listClassPtr.push_back(klass);
    }

    // 跨头父类条目: Autogen 用 mapClassPtr 过滤 parentNameList,
    // 祖先缺席会丢掉 #EItemParentNames# 链(EItem/Referenced 等)
    for (const auto& kv : index)
    {
        if (result.collection->mapClassPtr.find(kv.first)
            != result.collection->mapClassPtr.end())
            continue;
        CppInfo::ClassPtr parent(new CppInfo::Class);
        parent->name = kv.first;
        parent->parentNameList = kv.second.bases;
        parent->ifPureVirtual = classAbstract(kv.first, index);
        result.collection->mapClassPtr[kv.first] = parent;
    }

    // 需要生成的类: 指定过滤名优先; 否则取文件内最后一个类(ExeReflection 默认)
    std::string chosenName;
    if (!classNameFilter.empty())
    {
        for (TSNode c : classes)
        {
            const std::string full = qualifiedName(c, src);
            if (full.find(classNameFilter) != std::string::npos) chosenName = full;
        }
        if (chosenName.empty())
            result.warnings.push_back("class filter not found: " + classNameFilter);
    }
    if (chosenName.empty() && !classes.empty())
        chosenName = qualifiedName(classes.back(), src);
    if (!chosenName.empty())
        result.collection->needClassNameList.push_back(chosenName);

    ts_tree_delete(tree);
    ts_parser_delete(parser);
    return result;
}

std::string dumpAst(const std::string& filePath)
{
    std::ifstream in(filePath, std::ios::binary);
    if (!in) return "cannot open: " + filePath;
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string src = ss.str();

    TSParser* parser = ts_parser_new();
    if (!parser || !ts_parser_set_language(parser, tree_sitter_cpp()))
    {
        if (parser) ts_parser_delete(parser);
        return "language load failed";
    }
    const std::string prepared = prepareParseText(src);
    TSTree* tree = ts_parser_parse_string(parser, nullptr, prepared.data(),
                                          (uint32_t)prepared.size());
    if (!tree)
    {
        ts_parser_delete(parser);
        return "parse failed";
    }
    char* sexp = ts_node_string(ts_tree_root_node(tree));
    std::string out = sexp ? sexp : "";
    if (sexp) std::free(sexp);
    ts_tree_delete(tree);
    ts_parser_delete(parser);
    return out;
}

} // namespace tsref
