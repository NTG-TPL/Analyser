#include "metric_accumulator_impl/average_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

double AverageAccumulator::Get() const {
    RequireFinalized(accumulator_name);
    return average;
}
}  // namespace analyser::metric_accumulator::metric_accumulator_impl
