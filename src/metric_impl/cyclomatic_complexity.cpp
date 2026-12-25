#include "metric_impl/cyclomatic_complexity.hpp"

#include <algorithm>
#include <array>

#include "ast_node.hpp"

namespace analyser::metric::metric_impl {

std::string CyclomaticComplexityMetric::Name() const { return kName; }

MetricResult::ValueType CyclomaticComplexityMetric::CalculateImpl(const function::Function &f) const {
    constexpr int base_complexity = 1;
    constexpr auto complexity_nodes = std::to_array<NodeType>({
        NodeType::IfStatement,
        NodeType::ElifClause,
        NodeType::WhileStatement,
        NodeType::ForStatement,
        NodeType::TryStatement,
        NodeType::ExceptClause,
        NodeType::FinallyClause,
        NodeType::CaseClause,
        NodeType::AssertStatement,
        NodeType::ConditionalExpression,
    });

    const auto branches = std::ranges::count_if(
        FunctionBody(f.ast), [&](const AstNode &node) { return std::ranges::contains(complexity_nodes, node.type); });
    return base_complexity + static_cast<int>(branches);
}

}  // namespace analyser::metric::metric_impl
