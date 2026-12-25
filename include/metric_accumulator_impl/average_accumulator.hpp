#pragma once

#include "metric_accumulator_impl/numeric_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

struct AverageAccumulator : public NumericAccumulator {
    AverageAccumulator() : NumericAccumulator("AverageAccumulator") {}

    double Get() const;
};

}  // namespace analyser::metric_accumulator::metric_accumulator_impl
