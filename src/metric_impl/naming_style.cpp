#include "metric_impl/naming_style.hpp"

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

namespace analyser::metric::metric_impl {

namespace {
constexpr char unknown_style[] = "Unknown";
constexpr char snake_case[] = "Snake Case";
constexpr char pascal_case[] = "Pascal Case";
constexpr char camel_case[] = "Camel Case";
constexpr char lower_case[] = "Lower Case";
constexpr char underscore = '_';
constexpr char hyphen = '-';
}

std::string NamingStyleMetric::Name() const { return kName; }

MetricResult::ValueType NamingStyleMetric::CalculateImpl(const function::Function &f) const {
    auto &functionName = f.name;
    bool hasUnderscore = functionName.find(underscore) != std::string::npos;
    bool hasHyphen = functionName.find(hyphen) != std::string::npos;
    bool hasUpper = std::any_of(functionName.begin(), functionName.end(), [](char c) { return isupper(c); });

    if (hasHyphen) {
        return unknown_style;
    }

    // Проверяем snake_case
    if (hasUnderscore) {
        // Должны быть только строчные буквы и подчеркивания
        bool allLower = std::all_of(functionName.begin(), functionName.end(),
                                    [](char c) { return islower(c) || c == underscore || isdigit(c); });
        if (allLower) {
            return snake_case;
        }
        return unknown_style;
    }

    // Проверяем PascalCase/CamelCase
    if (hasUpper) {
        // Первая буква заглавная - PascalCase
        if (isupper(functionName[0])) {
            return pascal_case;
        }
        // Первая буква строчная - camelCase
        else {
            return camel_case;
        }
    }

    // Все символы строчные без разделителей
    return lower_case;
}

}  // namespace analyser::metric::metric_impl
