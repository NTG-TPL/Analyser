#include "metric_impl/cyclomatic_complexity.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, CountsBranchesAndBasePath) {
    EXPECT_EQ(CyclomaticComplexityMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().complexity));
}

}  // namespace analyser::metric::metric_impl
