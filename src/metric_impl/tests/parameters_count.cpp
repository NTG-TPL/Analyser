#include "metric_impl/parameters_count.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, CountsParameters) {
    EXPECT_EQ(CountParametersMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().parameters));
}

TEST(CountParametersMetric, CountsMultilineParameters) {
    ExpectMetricValues(CountParametersMetric{}, "multiline_signature.py", {{"add", 2}});
}

TEST(CountParametersMetric, CountsDifferentParameterKinds) {
    ExpectMetricValues(CountParametersMetric{}, "parameter_kinds.py", {{"method", 4}, {"variadic", 5}});
}

}  // namespace analyser::metric::metric_impl
