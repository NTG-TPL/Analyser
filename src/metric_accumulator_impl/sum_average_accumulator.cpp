#include "metric_accumulator_impl/sum_average_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

SumAverageAccumulator::SumAverage SumAverageAccumulator::Get() const {
    RequireFinalized(accumulator_name);
    return {sum, average};
}
}  // namespace analyser::metric_accumulator::metric_accumulator_impl
