#include "metric_impl/code_lines_count.hpp"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <unordered_set>

#include "ast_node.hpp"

namespace analyzer::metric::metric_impl {

namespace {
constexpr std::string_view body_field = "body: ";
constexpr std::string_view block_node = "block";
constexpr std::string_view source_whitespace = " \t\r\f";
constexpr char comment_prefix = '#';
}


std::string CodeLinesCountMetric::Name() const { return kName; }

MetricResult::ValueType CodeLinesCountMetric::CalculateImpl(const function::Function &f) const {
    const auto nodes = ReadAstNodes(f.ast);
    const auto body =
        std::ranges::find_if(nodes, [](const AstNode &node) { return node.field == body_field && node.type == block_node; });
    if (body == nodes.end()) {
        return 0;
    }

    const int first_line = body->start_line;
    const int last_line = body->end_line - (body->end_column == 0);
    const auto body_nodes = std::ranges::subrange(std::next(body), nodes.end()) |
                            std::views::take_while([&](const AstNode &node) { return node.indent > body->indent; });

    if (f.source_lines.empty()) {
        std::unordered_set<int> lines;
        auto code_nodes = body_nodes | std::views::filter([](const AstNode &node) {
                              return node.type != comment_node && node.type != block_node;
                          });
        std::ranges::for_each(code_nodes, [&lines](const AstNode &node) {
            lines.insert(node.start_line);
            if (node.end_column != 0) {
                lines.insert(node.end_line);
            }
        });
        return static_cast<int>(lines.size());
    }

    const auto comment_lines = body_nodes |
                               std::views::filter([](const AstNode &node) { return node.type == comment_node; }) |
                               std::views::transform(&AstNode::start_line) | std::ranges::to<std::unordered_set<int>>();

    const auto lines =
        std::views::iota(first_line) | std::views::take_while([last_line](int line) { return line <= last_line; });
    return static_cast<int>(std::ranges::count_if(lines, [&](int line) {
        const auto &source = f.source_lines.at(line - nodes.front().start_line);
        const auto first = source.find_first_not_of(source_whitespace);
        return first != std::string::npos && !(source[first] == comment_prefix && comment_lines.contains(line));
    }));
}

}  // namespace analyzer::metric::metric_impl
