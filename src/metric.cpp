#include "metric.hpp"

#include <memory>
#include <ranges>
#include <stdexcept>
#include <utility>

#include "function.hpp"

namespace analyser::metric {
void MetricExtractor::RegisterMetric(std::unique_ptr<IMetric> metric) {
    if (!metric) {
        throw std::invalid_argument("Cannot register a null metric");
    }
    metrics.push_back(std::move(metric));
}

MetricResults MetricExtractor::Get(const function::Function &func) const {
    return metrics |
           std::views::transform([&func](const auto &metric) { return metric->Calculate(func); }) |
           std::ranges::to<MetricResults>();
}

}  // namespace analyser::metric
