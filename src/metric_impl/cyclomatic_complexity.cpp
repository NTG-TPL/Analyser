#include "metric_impl/cyclomatic_complexity.hpp"

#include <algorithm>
#include <array>
#include <string_view>

#include "ast_node.hpp"

namespace analyser::metric::metric_impl {

std::string CyclomaticComplexityMetric::Name() const { return kName; }

MetricResult::ValueType CyclomaticComplexityMetric::CalculateImpl(const function::Function &f) const {
    constexpr int base_complexity = 1;
    constexpr auto complexity_nodes = std::to_array<std::string_view>({
        "if_statement",
        "elif_clause",
        "while_statement",
        "for_statement",
        "try_statement",
        "except_clause",
        "finally_clause",
        "case_clause",
        "assert_statement",
        "conditional_expression",
    });

    const auto nodes = ReadAstNodes(f.ast);
    const auto branches = std::ranges::count_if(
        nodes, [&](const AstNode &node) { return std::ranges::contains(complexity_nodes, node.type); });
    return base_complexity + static_cast<int>(branches);
}

}  // namespace analyser::metric::metric_impl
