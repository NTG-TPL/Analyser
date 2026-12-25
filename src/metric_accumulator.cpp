#include "metric_accumulator.hpp"

#include <algorithm>
#include <format>
#include <ranges>
#include <stdexcept>

namespace analyser::metric_accumulator {

void IAccumulator::RequireFinalized(std::string_view accumulator_name) const {
    if (!is_finalized) {
        throw std::runtime_error(std::format("{}::Get() called before Finalize()", accumulator_name));
    }
}

IAccumulator &MetricsAccumulator::FindAccumulator(const std::string &metric_name) const {
    const auto it = accumulators.find(metric_name);
    if (it == accumulators.end()) {
        throw std::runtime_error(std::format("No accumulator registered for metric: {}", metric_name));
    }
    return *it->second;
}

void MetricsAccumulator::AccumulateNextFunctionResults(const std::vector<metric::MetricResult> &metric_results) const {
    std::ranges::for_each(metric_results,
                          [this](const auto &result) { FindAccumulator(result.metric_name).Accumulate(result); });
}

void MetricsAccumulator::ResetAccumulators() {
    std::ranges::for_each(accumulators | std::views::values, &IAccumulator::Reset);
}

}  // namespace analyser::metric_accumulator
