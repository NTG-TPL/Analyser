#include "function.hpp"

#include <algorithm>
#include <ranges>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <range/v3/algorithm/for_each.hpp>
#include <range/v3/view/generate.hpp>
#include <range/v3/view/take_while.hpp>

namespace analyser::function {

namespace {
namespace rs = std::ranges;
namespace rv = std::views;
namespace rs3 = ranges;
namespace rv3 = ranges::views;

const std::string unknown_name = "unknown";
constexpr size_t inclusive_to_exclusive_offset = 1;

using Subtree = std::span<AstNode>;

Subtree NextDefinition(Subtree &remaining) {
    const auto root = rs::find_if(remaining, [](const AstNode &node) {
        return node.type == NodeType::FunctionDefinition || node.type == NodeType::ClassDefinition;
    });
    remaining = remaining.subspan(root - remaining.begin());
    const auto definition = remaining.first(AstSubtree(remaining).size());
    remaining = remaining.subspan(definition.size());
    return definition;
}

auto Definitions(Subtree nodes) {
    auto next = [nodes]() mutable { return NextDefinition(nodes); };
    return rv3::generate(next) | rv3::take_while([](Subtree definition) { return !definition.empty(); });
}

std::string GetNameFromSource(std::span<const AstNode> definition, const std::vector<std::string> &lines) {
    const auto child_indent = definition.front().indent + ast_indent_width;
    const auto children = definition.subspan(1) |
                          rv::take_while([child_indent](const AstNode &node) { return node.indent >= child_indent; });
    const auto name = rs::find_if(children, [child_indent](const AstNode &node) {
        return node.indent == child_indent && node.field == NodeField::Name && node.type == NodeType::Identifier;
    });
    if (name == children.end() ||
        std::cmp_greater_equal(name->start_line, lines.size()) ||
        name->start_line < 0 ||
        name->start_line != name->end_line ||
        name->start_column < 0 ||
        name->start_column >= name->end_column) {
        return unknown_name;
    }
    const auto &line = lines[name->start_line];
    if (std::cmp_greater(name->end_column, line.size())) {
        return unknown_name;
    }
    return line.substr(name->start_column, name->end_column - name->start_column);
}

Function ExtractFunction(const file::File &file, Subtree subtree) {
    const auto &root = subtree.front();
    Function func{.filename = file.name, .name = GetNameFromSource(subtree, file.source_lines)};
    if (root.start_line >= 0 &&
        root.end_line >= root.start_line &&
        std::cmp_less(root.start_line, file.source_lines.size())) {
        const auto end_line = static_cast<size_t>(root.end_line) + inclusive_to_exclusive_offset;
        const auto first = file.source_lines.begin() + root.start_line;
        const auto last = file.source_lines.begin() + std::min(end_line, file.source_lines.size());
        func.source_lines.assign(first, last);
    }
    func.ast = subtree | rv::as_rvalue | rs::to<std::vector>();
    return func;
}

void ExtractClassMethods(const file::File &file, Subtree definition, const std::string &parent_class_name,
                         std::vector<Function> &functions) {
    const auto name = GetNameFromSource(definition, file.source_lines);
    const auto qualified_name = parent_class_name.empty() ? name : parent_class_name + "." + name;
    std::vector<Subtree> nested_classes;

    rs3::for_each(Definitions(definition.subspan(1)), [&](Subtree member) {
        if (member.front().type == NodeType::ClassDefinition) {
            nested_classes.push_back(member);
            return;
        }
        auto method = ExtractFunction(file, member);
        method.class_name = qualified_name;
        functions.push_back(std::move(method));
    });

    rs::for_each(nested_classes, [&](Subtree nested) { ExtractClassMethods(file, nested, qualified_name, functions); });
}
}  // namespace

std::vector<Function> FunctionExtractor::Get(const file::File &file) {
    auto nodes = ReadAstNodes(file.ast);
    std::vector<Function> functions;
    rs3::for_each(Definitions(nodes), [&](Subtree definition) {
        if (definition.front().type == NodeType::ClassDefinition) {
            ExtractClassMethods(file, definition, {}, functions);
        } else {
            functions.push_back(ExtractFunction(file, definition));
        }
    });
    return functions;
}

}  // namespace analyser::function
