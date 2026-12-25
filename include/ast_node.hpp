#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "utils.hpp"

namespace analyser {

inline constexpr size_t ast_indent_width = 2;
inline constexpr char node_open = '(';
inline constexpr char node_close = ')';
inline constexpr char coordinate_close = ']';
inline constexpr char coordinate_separator = ',';

enum class NodeType : std::uint8_t {
    Unknown,
    Identifier,
    Block,
    Comment,
    FunctionDefinition,
    ClassDefinition,
    Parameters,
    TypedParameter,
    DefaultParameter,
    TypedDefaultParameter,
    ListSplatPattern,
    DictionarySplatPattern,
    TuplePattern,
    IfStatement,
    ElifClause,
    WhileStatement,
    ForStatement,
    TryStatement,
    ExceptClause,
    FinallyClause,
    CaseClause,
    AssertStatement,
    ConditionalExpression,
};

enum class NodeField : std::uint8_t { Unknown, Name, Body };

namespace detail {
template <typename Enum>
struct AstLabel {
    std::string_view text;
    Enum value;
};

inline constexpr auto node_types = std::to_array<AstLabel<NodeType>>({
    {"identifier", NodeType::Identifier},
    {"block", NodeType::Block},
    {"comment", NodeType::Comment},
    {"function_definition", NodeType::FunctionDefinition},
    {"class_definition", NodeType::ClassDefinition},
    {"parameters", NodeType::Parameters},
    {"typed_parameter", NodeType::TypedParameter},
    {"default_parameter", NodeType::DefaultParameter},
    {"typed_default_parameter", NodeType::TypedDefaultParameter},
    {"list_splat_pattern", NodeType::ListSplatPattern},
    {"dictionary_splat_pattern", NodeType::DictionarySplatPattern},
    {"tuple_pattern", NodeType::TuplePattern},
    {"if_statement", NodeType::IfStatement},
    {"elif_clause", NodeType::ElifClause},
    {"while_statement", NodeType::WhileStatement},
    {"for_statement", NodeType::ForStatement},
    {"try_statement", NodeType::TryStatement},
    {"except_clause", NodeType::ExceptClause},
    {"finally_clause", NodeType::FinallyClause},
    {"case_clause", NodeType::CaseClause},
    {"assert_statement", NodeType::AssertStatement},
    {"conditional_expression", NodeType::ConditionalExpression},
});

inline constexpr auto node_fields = std::to_array<AstLabel<NodeField>>({
    {"name: ", NodeField::Name},
    {"body: ", NodeField::Body},
});

template <typename Enum, size_t Size>
constexpr Enum LookupAstLabel(std::string_view text, const std::array<AstLabel<Enum>, Size> &labels) {
    const auto it = std::ranges::find(labels, text, &AstLabel<Enum>::text);
    return it == labels.end() ? Enum::Unknown : it->value;
}
}  // namespace detail

inline int ParseAstColumn(std::string_view coordinates, size_t separator) {
    constexpr std::string_view whitespace = " \t";
    if (separator == std::string_view::npos) {
        throw std::invalid_argument("Missing AST coordinate separator");
    }
    const auto column = coordinates.find_first_not_of(whitespace, separator + 1);
    if (column == std::string_view::npos) {
        throw std::invalid_argument("Missing AST column");
    }
    return ToInt(coordinates.substr(column));
}

struct AstNode {
    NodeType type;
    NodeField field;
    size_t indent;
    int start_line;
    int start_column;
    int end_line;
    int end_column;

    static constexpr NodeType ParseType(std::string_view text) {
        return detail::LookupAstLabel(text, detail::node_types);
    }

    static constexpr NodeField ParseField(std::string_view text) {
        return detail::LookupAstLabel(text, detail::node_fields);
    }
};

inline std::span<const AstNode> AstSubtree(std::span<const AstNode> nodes) {
    if (nodes.empty()) {
        return {};
    }
    const auto end = std::ranges::find_if(
        nodes.subspan(1), [indent = nodes.front().indent](const AstNode &node) { return node.indent <= indent; });
    return {nodes.begin(), end};
}

inline std::span<const AstNode> FunctionBody(std::span<const AstNode> nodes) {
    const auto body = std::ranges::find_if(
        nodes, [](const AstNode &node) { return node.field == NodeField::Body && node.type == NodeType::Block; });
    return AstSubtree({body, nodes.end()});
}

inline std::optional<AstNode> ParseAstNode(std::string_view line) {
    constexpr std::string_view range_start_marker = " [";
    constexpr std::string_view range_separator_marker = "] - [";

    const auto indent = line.find_first_not_of(' ');
    const auto node_start = line.find(node_open);
    if (node_start == std::string_view::npos) {
        return std::nullopt;
    }

    const auto range_start = line.find(range_start_marker, node_start);
    const auto range_separator = line.find(range_separator_marker, range_start);
    if (range_separator == std::string_view::npos) {
        return std::nullopt;
    }

    const auto start_position = range_start + range_start_marker.size();
    const auto end_position = range_separator + range_separator_marker.size();
    const auto range_end = line.find(coordinate_close, end_position);
    const auto start_comma = line.find(coordinate_separator, range_start);
    const auto end_comma = line.find(coordinate_separator, end_position);
    if (range_end == std::string_view::npos || start_comma >= range_separator || end_comma >= range_end) {
        return std::nullopt;
    }

    return AstNode{
        .type = AstNode::ParseType(line.substr(node_start + 1, range_start - node_start - 1)),
        .field = AstNode::ParseField(line.substr(indent, node_start - indent)),
        .indent = indent,
        .start_line = ToInt(line.substr(start_position, start_comma - start_position)),
        .start_column = ParseAstColumn(line.substr(0, range_separator), start_comma),
        .end_line = ToInt(line.substr(end_position, end_comma - end_position)),
        .end_column = ParseAstColumn(line.substr(0, range_end), end_comma),
    };
}

inline std::vector<AstNode> ReadAstNodes(std::string_view ast) {
    std::vector<AstNode> nodes;
    size_t depth = 0;
    std::ranges::for_each(ast | std::views::split('\n'), [&](auto chars) {
        const std::string_view line(chars.begin(), chars.end());
        auto node = ParseAstNode(line);
        if (!node) {
            if (line.contains(node_open)) {
                throw std::runtime_error("Malformed tree-sitter AST node: " + std::string(line));
            }
            return;
        }
        ++depth;
        const auto closed = std::ranges::count(line, node_close);
        if (std::cmp_greater(closed, depth)) {
            throw std::runtime_error("Unexpected closing parenthesis in tree-sitter AST");
        }
        depth -= closed;
        nodes.push_back(std::move(*node));
    });
    if (depth != 0) {
        throw std::runtime_error("Unclosed node in tree-sitter AST");
    }
    return nodes;
}

}  // namespace analyser
