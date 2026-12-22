#include "function.hpp"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "ast_node.hpp"
#include "file.hpp"
#include "utils.hpp"

namespace fs = std::filesystem;
namespace rv = std::ranges::views;
namespace rs = std::ranges;

namespace analyser::function {

namespace {
constexpr char unknown_name[] = "unknown";
constexpr std::string_view function_marker = "(function_definition";
constexpr std::string_view class_marker = "(class_definition";
constexpr std::string_view identifier_marker = "(identifier";
constexpr std::string_view name_field = "name:";
constexpr std::string_view class_keyword = "class";
constexpr std::string_view class_name_whitespace = " \t";
constexpr std::string_view class_name_delimiters = " :{(";
}

std::pair<FunctionExtractor::Position, size_t> FunctionExtractor::ParseAstPosition(std::string_view ast,
                                                                                   size_t offset) {
    const auto open = ast.find(coordinate_open, offset);
    const auto close = ast.find(coordinate_close, open);
    const auto coords = ast.substr(open + 1, close - open - 1);
    const auto separator = coords.find(coordinate_separator);
    const auto line = static_cast<size_t>(ToInt(coords.substr(0, separator)));
    const auto column = static_cast<size_t>(ParseAstColumn(coords, separator));
    return {Position{line, column}, close};
}

std::vector<Function> FunctionExtractor::Get(const analyser::file::File &file) {
    std::vector<Function> functions;
    size_t start = 0;
    const std::string &ast = file.ast;

    while ((start = ast.find(function_marker, start)) != std::string::npos) {
        size_t open_braces = 1;
        size_t end = start + function_marker.size();

        while (end < ast.size() && open_braces > 0) {
            if (ast[end] == node_open) {
                open_braces++;
            } else if (ast[end] == node_close) {
                open_braces--;
            }
            end++;
        }

        auto func_ast = ast.substr(start, end - start);
        auto name_loc = GetNameLocation(func_ast);
        std::string func_name = GetNameFromSource(func_ast, file.source_lines);

        Function func{.filename = file.name, .class_name = std::nullopt, .name = func_name, .ast = std::move(func_ast)};
        if (const auto node = ParseAstNode(func.ast); node && std::cmp_less(node->start_line, file.source_lines.size())) {
            constexpr size_t inclusive_to_exclusive_offset = 1;
            const auto first = file.source_lines.begin() + node->start_line;
            const auto end_line_exclusive = static_cast<size_t>(node->end_line) + inclusive_to_exclusive_offset;
            const auto last = file.source_lines.begin() + std::min(end_line_exclusive, file.source_lines.size());
            func.source_lines.assign(first, last);
        }

        auto class_info = FindEnclosingClass(ast, name_loc);
        if (class_info) {
            func.class_name = GetClassNameFromSource(*class_info, file.source_lines);
        }

        functions.push_back(std::move(func));
        start = end;
    }

    return functions;
}

FunctionExtractor::FunctionNameLocation FunctionExtractor::GetNameLocation(const std::string &function_ast) {
    size_t id_pos = function_ast.find(identifier_marker);
    if (id_pos == std::string::npos) {
        return {};
    }

    const auto [start, coord_end] = ParseAstPosition(function_ast, id_pos);
    const auto end = ParseAstPosition(function_ast, coord_end).first;

    return {start, end, {}};
}

std::string FunctionExtractor::GetNameFromSource(const std::string &function_ast,
                                                 const std::vector<std::string> &lines) {
    auto loc = GetNameLocation(function_ast);
    if (loc.start.line >= lines.size()) {
        return unknown_name;
    }

    const std::string &target_line = lines[loc.start.line];
    if (loc.start.col >= target_line.size()) {
        return unknown_name;
    }

    return target_line.substr(loc.start.col, loc.end.col - loc.start.col);
}

std::optional<FunctionExtractor::ClassInfo>
FunctionExtractor::FindEnclosingClass(const std::string &ast, const FunctionNameLocation &func_loc) {
    size_t class_pos = 0;
    std::optional<ClassInfo> last_enclosing_class;

    while ((class_pos = ast.find(class_marker, class_pos)) != std::string::npos) {
        const auto [class_start, coord_end] = ParseAstPosition(ast, class_pos);
        const auto dash = ast.find(range_dash, coord_end);
        const auto [class_end, second_coord_end] = ParseAstPosition(ast, dash);

        if (func_loc.start.line > class_start.line ||
            (func_loc.start.line == class_start.line && func_loc.start.col >= class_start.col)) {
            if (func_loc.start.line < class_end.line ||
                (func_loc.start.line == class_end.line && func_loc.start.col <= class_end.col)) {
                size_t name_start = ast.find(name_field, coord_end);
                if (name_start != std::string::npos) {
                    size_t id_start = ast.find(identifier_marker, name_start);
                    if (id_start != std::string::npos) {
                        size_t id_coord_start = ast.find(coordinate_open, id_start);
                        size_t id_coord_end = ast.find(coordinate_close, id_coord_start);
                        std::string id_coords = ast.substr(id_coord_start + 1, id_coord_end - id_coord_start - 1);

                        ClassInfo class_info;
                        class_info.start = class_start;
                        class_info.end = class_end;
                        last_enclosing_class = class_info;
                    }
                }
            }
        }

        class_pos = second_coord_end;
    }

    return last_enclosing_class;
}

std::string FunctionExtractor::GetClassNameFromSource(const ClassInfo &class_info,
                                                      const std::vector<std::string> &lines) {
    if (class_info.start.line >= lines.size()) {
        return unknown_name;
    }

    const std::string &class_line = lines[class_info.start.line];

    size_t class_pos = class_line.find(class_keyword);
    if (class_pos == std::string::npos) {
        return unknown_name;
    }

    size_t name_start = class_line.find_first_not_of(class_name_whitespace, class_pos + class_keyword.size());
    if (name_start == std::string::npos) {
        return unknown_name;
    }

    size_t name_end = class_line.find_first_of(class_name_delimiters, name_start);
    if (name_end == std::string::npos) {
        name_end = class_line.length();
    }

    return class_line.substr(name_start, name_end - name_start);
}

}  // namespace analyser::function
