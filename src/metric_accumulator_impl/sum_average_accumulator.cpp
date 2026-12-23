#include "metric_accumulator_impl/sum_average_accumulator.hpp"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <ranges>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace analyser::metric_accumulator::metric_accumulator_impl {

void SumAverageAccumulator::Accumulate(const metric::MetricResult &metric_result) {
    const auto *value = std::get_if<int>(&metric_result.value);
    if (!value) {
        throw std::runtime_error("Expected an integer for metric: " + metric_result.metric_name);
    }
    sum += *value;
    is_finalized = false;
    count++;
}
void SumAverageAccumulator::Finalize() {
    if (count == 0) {
        throw std::runtime_error("SumAverageAccumulator cannot compute an average without values");
    }
    average = static_cast<double>(sum) / count;
    is_finalized = true;
}

void SumAverageAccumulator::Reset() {
    is_finalized = false;
    sum = 0;
    count = 0;
    average = 0;
}

SumAverageAccumulator::SumAverage SumAverageAccumulator::Get() const {
    if (!is_finalized) {
        throw std::runtime_error("SumAverageAccumulator::Get() called before Finalize()");
    }
    return {sum, average};
}
}  // namespace analyser::metric_accumulator::metric_accumulator_impl
