#include "metric_impl/cyclomatic_complexity.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, CountsBranchesAndBasePath) {
    EXPECT_EQ(CyclomaticComplexityMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().complexity));
}

TEST(CyclomaticComplexityMetric, CountsBranchingConstructs) {
    ExpectMetricValues(CyclomaticComplexityMetric{}, "branches.py", {{"cleanup", 3}, {"recover", 4}, {"classify", 3}});
}

TEST(CyclomaticComplexityMetric, IgnoresConditionalInDefaultArgument) {
    ExpectMetricValues(CyclomaticComplexityMetric{}, "signature_branch.py", {{"choose", 1}});
}

}  // namespace analyser::metric::metric_impl
