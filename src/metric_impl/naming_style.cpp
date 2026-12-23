#include "metric_impl/naming_style.hpp"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cctype>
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
}  // namespace

std::string NamingStyleMetric::Name() const { return kName; }

MetricResult::ValueType NamingStyleMetric::CalculateImpl(const function::Function &f) const {
    const auto &function_name = f.name;
    const bool has_underscore = function_name.find(underscore) != std::string::npos;
    const bool has_hyphen = function_name.find(hyphen) != std::string::npos;
    const bool has_upper = std::ranges::any_of(function_name, [](unsigned char c) { return std::isupper(c); });

    if (function_name.empty() || has_hyphen) {
        return unknown_style;
    }

    // Проверяем snake_case
    if (has_underscore) {
        // Должны быть только строчные буквы и подчеркивания
        const bool all_lower = std::ranges::all_of(
            function_name, [](unsigned char c) { return std::islower(c) || c == underscore || std::isdigit(c); });
        if (all_lower) {
            return snake_case;
        }
        return unknown_style;
    }

    // Проверяем PascalCase/CamelCase
    if (has_upper) {
        // Первая буква заглавная - PascalCase
        if (std::isupper(static_cast<unsigned char>(function_name.front()))) {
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
