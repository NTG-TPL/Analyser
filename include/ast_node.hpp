#pragma once

#include <algorithm>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "utils.hpp"

namespace analyser {

inline constexpr char node_open = '(';
inline constexpr char node_close = ')';
inline constexpr char coordinate_open = '[';
inline constexpr char coordinate_close = ']';
inline constexpr char range_dash = '-';
inline constexpr std::string_view comment_node = "comment";
inline constexpr char coordinate_separator = ',';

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
    std::string_view type;
    std::string_view field;
    size_t indent;
    int start_line;
    int end_line;
    int end_column;
};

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
        .type = line.substr(node_start + 1, range_start - node_start - 1),
        .field = line.substr(indent, node_start - indent),
        .indent = indent,
        .start_line = ToInt(line.substr(start_position, start_comma - start_position)),
        .end_line = ToInt(line.substr(end_position, end_comma - end_position)),
        .end_column = ParseAstColumn(line.substr(0, range_end), end_comma),
    };
}

inline std::vector<AstNode> ReadAstNodes(std::string_view ast) {
    std::vector<AstNode> nodes;
    std::ranges::for_each(ast | std::views::split('\n'), [&nodes](auto line) {
        if (auto node = ParseAstNode({line.begin(), line.end()})) {
            nodes.push_back(*node);
        }
    });
    return nodes;
}

}  // namespace analyser
