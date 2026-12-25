#pragma once

#include <algorithm>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

#include "file.hpp"
#include "function.hpp"
#include "metric.hpp"
#include "metric_accumulator.hpp"

namespace analyser {

namespace rv = std::ranges::views;
namespace rs = std::ranges;

using FunctionAnalysis = std::pair<function::Function, metric::MetricResults>;

inline auto AnalyseFunctions(const std::vector<std::string> &files, const metric::MetricExtractor &metric_extractor) {
    const auto load = [](const std::string &filename) { return file::File(filename); };
    const auto extract_functions = [](const file::File &source) { return function::FunctionExtractor{}.Get(source); };
    const auto analyse = [&metric_extractor](function::Function func) {
        auto results = metric_extractor.Get(func);
        return FunctionAnalysis{std::move(func), std::move(results)};
    };

    return files |
           rv::transform(load) |
           rv::transform(extract_functions) |
           rv::join |
           rv::as_rvalue |
           rv::transform(analyse) |
           rs::to<std::vector>();
}

auto SplitByClasses(auto &&analysis) {
    return std::forward<decltype(analysis)>(analysis) |
           rv::filter([](const auto &entry) { return entry.first.class_name.has_value(); }) |
           rv::chunk_by([](const auto &left, const auto &right) {
               return left.first.filename == right.first.filename && left.first.class_name == right.first.class_name;
           });
}

auto SplitByFiles(auto &&analysis) {
    return std::forward<decltype(analysis)>(analysis) | rv::chunk_by([](const auto &left, const auto &right) {
               return left.first.filename == right.first.filename;
           });
}

void AccumulateFunctionAnalysis(const auto &analysis,
                                const analyser::metric_accumulator::MetricsAccumulator &accumulator) {
    std::ranges::for_each(analysis | std::views::values,
                          [&accumulator](const auto &results) { accumulator.AccumulateNextFunctionResults(results); });
}

}  // namespace analyser
