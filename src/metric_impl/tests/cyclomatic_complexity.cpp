#include "metric_impl/cyclomatic_complexity.hpp"

#include <gtest/gtest.h>

#include "file.hpp"

namespace analyser::metric::metric_impl {

class CyclomaticComplexityTest : public testing::TestWithParam<std::pair<const char *, int>> {};

TEST_P(CyclomaticComplexityTest, CountsBranchesByPythonNodeType) {
    const auto &[filename, expected] = GetParam();
    const auto functions = function::FunctionExtractor{}.Get(file::File(filename));
    ASSERT_EQ(functions.size(), 1);
    EXPECT_EQ(CyclomaticComplexityMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(expected));
}

INSTANTIATE_TEST_SUITE_P(PythonFiles, CyclomaticComplexityTest,
                         testing::Values(std::pair{"simple.py", 2}, std::pair{"nested_if.py", 5},
                                         std::pair{"loops.py", 4}, std::pair{"exceptions.py", 5},
                                         std::pair{"match_case.py", 4}, std::pair{"ternary.py", 3}));

}  // namespace analyser::metric::metric_impl
