#pragma once

#include <compare>

#include "metric_accumulator_impl/numeric_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

struct SumAverageAccumulator : public NumericAccumulator {
    struct SumAverage {
        int sum;
        double average;
        auto operator<=>(const SumAverage &) const = default;
    };

    SumAverageAccumulator() : NumericAccumulator("SumAverageAccumulator") {}

    SumAverage Get() const;
};

}  // namespace analyser::metric_accumulator::metric_accumulator_impl
