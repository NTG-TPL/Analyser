#include "metric_accumulator.hpp"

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
#include <string>
#include <variant>
#include <vector>

namespace analyser::metric_accumulator {

void IAccumulator::RequireFinalized(std::string_view accumulator_name) const {
    if (!is_finalized) {
        throw std::runtime_error(std::format("{}::Get() called before Finalize()", accumulator_name));
    }
}

IAccumulator &MetricsAccumulator::FindAccumulator(const std::string &metric_name) const {
    const auto it = accumulators.find(metric_name);
    if (it == accumulators.end()) {
        throw std::runtime_error(std::format("No accumulator registered for metric: {}", metric_name));
    }
    return *it->second;
}

/**
 * @brief Накапливает результаты метрик для одной функции.
 *
 * Эта функция принимает вектор результатов метрик (например, "цикломатическая сложность = 4",
 * "число строк = 12", "параметров = 3") и передаёт каждый результат соответствующему аккумулятору.
 *
 * Как это работает:
 * - Для каждого `metric_result` из `metric_results` извлекается имя метрики (`metric_name`).
 * - По этому имени в контейнере `accumulators` находится нужный аккумулятор.
 * - Вызывается метод `Accumulate(metric_result)`, который обновляет внутреннее состояние аккумулятора.
 */
void MetricsAccumulator::AccumulateNextFunctionResults(const std::vector<metric::MetricResult> &metric_results) const {
    rs::for_each(metric_results,
                 [this](const auto &result) { FindAccumulator(result.metric_name).Accumulate(result); });
}
/**
 * @brief Сбрасывает состояние всех аккумуляторов.
 *
 * Эта функция вызывается, когда нужно начать новую агрегацию (например, для нового файла или класса).
 * Она проходит по всем зарегистрированным аккумуляторам и вызывает у каждого метод `Reset()`,
 * который обнуляет накопленные значения (сумму, счётчик и т.д.).
 */
void MetricsAccumulator::ResetAccumulators() { rs::for_each(accumulators | rv::values, &IAccumulator::Reset); }

}  // namespace analyser::metric_accumulator
