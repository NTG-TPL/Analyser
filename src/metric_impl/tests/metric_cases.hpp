#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

#include "file.hpp"
#include "function.hpp"
#include "metric.hpp"

namespace analyser::metric::metric_impl {

struct MetricCase {
    const char *filename;
    const char *function_name;
    int lines;
    int complexity;
    int parameters;
    const char *style;
};

inline constexpr auto metric_cases = std::to_array<MetricCase>({
    {"comments.py", "Func_comments", 3, 1, 3, "Unknown"},
    {"exceptions.py", "Try_Exceptions", 7, 5, 0, "Unknown"},
    {"if.py", "testIf", 3, 2, 1, "Camel Case"},
    {"loops.py", "TestLoops", 6, 4, 1, "Pascal Case"},
    {"many_lines.py", "testmultiline", 11, 2, 0, "Lower Case"},
    {"many_parameters.py", "__test_multiparameters__", 1, 2, 5, "Snake Case"},
    {"match_case.py", "test_Match_case", 7, 4, 1, "Unknown"},
    {"nested_if.py", "Testnestedif", 8, 5, 2, "Pascal Case"},
    {"simple.py", "test_simple", 5, 2, 0, "Snake Case"},
    {"ternary.py", "teSt_ternary", 1, 3, 1, "Unknown"},
});

class PythonFunctionTest : public testing::TestWithParam<MetricCase> {
protected:
    void SetUp() override {
        auto functions = function::FunctionExtractor{}.Get(file::File(GetParam().filename));
        ASSERT_EQ(functions.size(), 1);
        ASSERT_EQ(functions.front().name, GetParam().function_name);
        func = std::move(functions.front());
    }

    function::Function func;
};

inline void ExpectMetricValues(const IMetric &metric, const std::string &filename,
                               std::initializer_list<std::pair<std::string_view, int>> expectations) {
    const auto functions = function::FunctionExtractor{}.Get(file::File(filename));
    std::ranges::for_each(expectations, [&](const auto &entry) {
        const auto &[name, expected] = entry;
        SCOPED_TRACE(filename + "::" + std::string(name));
        const auto it = std::ranges::find(functions, name, &function::Function::name);
        ASSERT_NE(it, functions.end());
        EXPECT_EQ(metric.Calculate(*it).value, MetricResult::ValueType(expected));
    });
}

}  // namespace analyser::metric::metric_impl
