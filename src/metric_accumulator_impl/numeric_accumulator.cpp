#include "metric_accumulator_impl/numeric_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

void NumericAccumulator::Accumulate(const metric::MetricResult &metric_result) {
    const auto *value = std::get_if<int>(&metric_result.value);
    if (!value) {
        throw std::invalid_argument(std::format("Expected an integer for metric: {}", metric_result.metric_name));
    }
    sum += *value;
    is_finalized = false;
    count++;
}

void NumericAccumulator::Finalize() {
    if (count == 0) {
        throw std::runtime_error(std::format("{} cannot compute an average without values", accumulator_name));
    }
    average = static_cast<double>(sum) / count;
    is_finalized = true;
}

void NumericAccumulator::Reset() {
    is_finalized = false;
    sum = 0;
    count = 0;
    average = 0;
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl
