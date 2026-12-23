#pragma once
#include <unistd.h>

#include <algorithm>
#include <any>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "metric.hpp"

namespace rv = std::ranges::views;
namespace rs = std::ranges;

namespace analyser::metric_accumulator {

struct IAccumulator {
    virtual void Accumulate(const metric::MetricResult &metric_result) = 0;
    virtual void Finalize() = 0;
    virtual void Reset() = 0;
    virtual ~IAccumulator() = default;

protected:
    void RequireFinalized(std::string_view accumulator_name) const;

    bool is_finalized = false;
};

struct MetricsAccumulator {
    template <typename Accumulator>
    void RegisterAccumulator(const std::string &metric_name, std::unique_ptr<Accumulator> acc) {
        if (!acc) {
            throw std::invalid_argument(std::format("Null accumulator for metric: {}", metric_name));
        }
        accumulators.try_emplace(metric_name, std::move(acc));
    }
    template <typename Accumulator>
    const Accumulator &GetFinalizedAccumulator(const std::string &metric_name) const {
        auto *acc = dynamic_cast<Accumulator *>(&FindAccumulator(metric_name));
        if (!acc) {
            throw std::invalid_argument(std::format("Incorrect accumulator type for metric: {}", metric_name));
        }
        acc->Finalize();
        return *acc;
    }
    void AccumulateNextFunctionResults(const std::vector<metric::MetricResult> &metric_results) const;

    void ResetAccumulators();

private:
    IAccumulator &FindAccumulator(const std::string &metric_name) const;
    std::unordered_map<std::string, std::unique_ptr<IAccumulator>> accumulators;
};

}  // namespace analyser::metric_accumulator
