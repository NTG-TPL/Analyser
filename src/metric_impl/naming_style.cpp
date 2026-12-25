#include "metric_impl/naming_style.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace analyser::metric::metric_impl {

namespace {
const std::string unknown_style = "Unknown";
const std::string snake_case = "Snake Case";
const std::string pascal_case = "Pascal Case";
const std::string camel_case = "Camel Case";
const std::string lower_case = "Lower Case";
constexpr char underscore = '_';
}  // namespace

std::string NamingStyleMetric::Name() const { return kName; }

MetricResult::ValueType NamingStyleMetric::CalculateImpl(const function::Function &f) const {
    const auto &name = f.name;
    const auto lower = [](unsigned char c) { return std::islower(c) != 0; };
    const auto upper = [](unsigned char c) { return std::isupper(c) != 0; };
    if (!std::ranges::any_of(name, lower)) {
        return unknown_style;
    }
    if (name.contains(underscore)) {
        const auto valid = [&](unsigned char c) { return lower(c) || c == underscore || std::isdigit(c); };
        return std::ranges::all_of(name, valid) ? snake_case : unknown_style;
    }
    if (std::ranges::all_of(name, lower)) {
        return lower_case;
    }
    const auto valid = [&](unsigned char c) { return lower(c) || upper(c) || std::isdigit(c); };
    if (!std::ranges::all_of(name, valid) || !std::ranges::any_of(name, upper)) {
        return unknown_style;
    }
    if (upper(name.front())) {
        return pascal_case;
    }
    return lower(name.front()) ? camel_case : unknown_style;
}

}  // namespace analyser::metric::metric_impl
