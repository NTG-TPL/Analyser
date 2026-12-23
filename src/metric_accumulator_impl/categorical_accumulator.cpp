#include "metric_accumulator_impl/categorical_accumulator.hpp"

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

void CategoricalAccumulator::Accumulate(const metric::MetricResult &metric_result) {
    const auto *category = std::get_if<std::string>(&metric_result.value);
    if (!category) {
        throw std::runtime_error("Expected a string for metric: " + metric_result.metric_name);
    }
    ++categories_freq[*category];
    is_finalized = false;
}

void CategoricalAccumulator::Finalize() { is_finalized = true; }

void CategoricalAccumulator::Reset() {
    is_finalized = false;
    categories_freq.clear();
}

const std::unordered_map<std::string, int> &CategoricalAccumulator::Get() const {
    if (!is_finalized) {
        throw std::runtime_error("CategoricalAccumulator::Get() called before Finalize()");
    }
    return categories_freq;
}
}  // namespace analyser::metric_accumulator::metric_accumulator_impl
