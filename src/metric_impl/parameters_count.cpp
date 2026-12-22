#include "metric_impl/parameters_count.hpp"

#include <algorithm>
#include <iterator>

#include "ast_node.hpp"

namespace analyser::metric::metric_impl {

namespace {
constexpr std::string_view parameters_node = "parameters";
constexpr std::string_view positional_separator = "positional_separator";
constexpr std::string_view keyword_separator = "keyword_separator";
}


std::string CountParametersMetric::Name() const { return kName; }

MetricResult::ValueType CountParametersMetric::CalculateImpl(const function::Function &f) const {
    const auto nodes = ReadAstNodes(f.ast);
    const auto parameters = std::ranges::find(nodes, parameters_node, &AstNode::type);
    if (parameters == nodes.end()) {
        return 0;
    }

    const auto parameter_nodes =
        std::ranges::subrange(std::next(parameters), nodes.end()) |
        std::views::take_while([&](const AstNode &node) { return node.indent > parameters->indent; });
    const auto count = std::ranges::count_if(parameter_nodes, [&](const AstNode &node) {
        return node.indent == parameters->indent + 2 && node.type != comment_node && node.type != positional_separator &&
               node.type != keyword_separator;
    });
    return static_cast<int>(count);
}

}  // namespace analyser::metric::metric_impl
