#include "metric_impl/naming_style.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, ClassifiesFunctionName) {
    EXPECT_EQ(NamingStyleMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().style));
}

}  // namespace analyser::metric::metric_impl
