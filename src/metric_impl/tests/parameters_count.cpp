#include "metric_impl/parameters_count.hpp"

#include <gtest/gtest.h>

#include <ranges>
#include <string_view>

#include "file.hpp"
#include "metric_impl/code_lines_count.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, CountsParameters) {
    EXPECT_EQ(CountParametersMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().parameters));
}

TEST(FunctionExtractor, AcceptsCompactCoordinates) {
    file::File source("parameter_kinds.py");
    source.ast = source.ast | std::views::split(std::string_view{", "}) | std::views::join_with(',') |
                 std::ranges::to<std::string>();

    const auto functions = function::FunctionExtractor{}.Get(source);
    ASSERT_EQ(functions.size(), 2);
    EXPECT_EQ(functions.front().class_name, "Example");
    EXPECT_EQ(functions.front().name, "method");
    EXPECT_FALSE(functions.back().class_name.has_value());
    EXPECT_EQ(functions.back().name, "variadic");
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(1));
}

TEST(CountParametersMetric, CountsOnlyParametersAndPreservesRegistrationOrder) {
    function::FunctionExtractor extractor;
    const auto functions = extractor.Get(file::File("parameter_kinds.py"));
    ASSERT_EQ(functions.size(), 2);
    EXPECT_EQ(functions.front().class_name, "Example");

    MetricExtractor metrics;
    metrics.RegisterMetric(std::make_unique<CountParametersMetric>());
    metrics.RegisterMetric(std::make_unique<CodeLinesCountMetric>());

    const auto method_results = metrics.Get(functions.front());
    ASSERT_EQ(method_results.size(), 2);
    EXPECT_EQ(method_results[0].metric_name, CountParametersMetric::kName);
    EXPECT_EQ(method_results[0].value, MetricResult::ValueType(4));
    EXPECT_EQ(method_results[1].metric_name, CodeLinesCountMetric::kName);
    EXPECT_EQ(method_results[1].value, MetricResult::ValueType(1));
    const auto variadic_results = metrics.Get(functions.back());
    ASSERT_EQ(variadic_results.size(), 2);
    EXPECT_EQ(variadic_results[0].value, MetricResult::ValueType(5));
    EXPECT_EQ(variadic_results[1].value, MetricResult::ValueType(3));
}

}  // namespace analyser::metric::metric_impl
