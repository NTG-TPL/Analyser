#include "metric_impl/parameters_count.hpp"

#include <algorithm>
#include <array>
#include <span>

#include "ast_node.hpp"

namespace analyser::metric::metric_impl {

namespace {
constexpr auto parameter_types = std::to_array<NodeType>({
    NodeType::Identifier,
    NodeType::TypedParameter,
    NodeType::DefaultParameter,
    NodeType::TypedDefaultParameter,
    NodeType::ListSplatPattern,
    NodeType::DictionarySplatPattern,
    NodeType::TuplePattern,
});
}  // namespace

std::string CountParametersMetric::Name() const { return kName; }

MetricResult::ValueType CountParametersMetric::CalculateImpl(const function::Function &f) const {
    const auto parameters = std::ranges::find(f.ast, NodeType::Parameters, &AstNode::type);
    if (parameters == f.ast.end()) {
        return 0;
    }
    const auto children = AstSubtree({parameters, f.ast.end()}).subspan(1);
    const auto count = std::ranges::count_if(children, [&](const AstNode &node) {
        return node.indent == parameters->indent + ast_indent_width &&
               std::ranges::contains(parameter_types, node.type);
    });
    return static_cast<int>(count);
}

}  // namespace analyser::metric::metric_impl
