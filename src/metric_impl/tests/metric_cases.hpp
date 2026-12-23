#pragma once

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <utility>

#include "file.hpp"
#include "function.hpp"

namespace analyser::metric::metric_impl {

struct MetricCase {
    const char *filename;
    int lines;
    int complexity;
    int parameters;
    const char *style;
};

inline constexpr auto metric_cases = std::to_array<MetricCase>({
    {"comments.py", 3, 1, 3, "Unknown"},
    {"exceptions.py", 7, 5, 0, "Unknown"},
    {"if.py", 3, 2, 1, "Camel Case"},
    {"loops.py", 6, 4, 1, "Pascal Case"},
    {"many_lines.py", 11, 2, 0, "Lower Case"},
    {"many_parameters.py", 1, 2, 5, "Snake Case"},
    {"match_case.py", 7, 4, 1, "Unknown"},
    {"nested_if.py", 8, 5, 2, "Pascal Case"},
    {"simple.py", 5, 2, 0, "Snake Case"},
    {"ternary.py", 1, 3, 1, "Unknown"},
    {"multiline_signature.py", 1, 1, 2, "Lower Case"},
    {"single_line.py", 1, 1, 0, "Lower Case"},
});

class PythonFunctionTest : public testing::TestWithParam<MetricCase> {
protected:
    void SetUp() override {
        auto functions = function::FunctionExtractor{}.Get(file::File(GetParam().filename));
        ASSERT_EQ(functions.size(), 1);
        func = std::move(functions.front());
    }

    function::Function func;
};

}  // namespace analyser::metric::metric_impl
