#include "metric.hpp"

#include <unistd.h>

#include <algorithm>
#include <any>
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
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "function.hpp"

namespace analyser::metric {
void MetricExtractor::RegisterMetric(std::unique_ptr<IMetric> metric) {
    if (!metric) {
        throw std::runtime_error("Cannot register a null metric");
    }
    metrics.push_back(std::move(metric));
}

/**
 * @brief Вычисляет все зарегистрированные метрики для заданной функции.
 *
 * Эта функция применяет каждый метрический объект из контейнера `metrics`
 * к переданной функции `func` и собирает результаты в вектор.
 */
MetricResults MetricExtractor::Get(const function::Function &func) const {
    return metrics | std::views::transform([&func](const auto &metric) { return metric->Calculate(func); }) |
           std::ranges::to<MetricResults>();
}

}  // namespace analyser::metric
