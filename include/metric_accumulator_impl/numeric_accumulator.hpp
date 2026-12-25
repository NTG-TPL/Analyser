#pragma once

#include <string_view>

#include "metric_accumulator.hpp"

namespace analyser::metric_accumulator::metric_accumulator_impl {

struct NumericAccumulator : public IAccumulator {
    void Accumulate(const metric::MetricResult &metric_result) override;
    void Finalize() override;
    void Reset() override;

protected:
    explicit NumericAccumulator(std::string_view name) : accumulator_name(name) {}

    std::string_view accumulator_name;
    int sum = 0;
    double average = 0;

private:
    int count = 0;
};

}  // namespace analyser::metric_accumulator::metric_accumulator_impl
