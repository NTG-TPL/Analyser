#include "metric_impl/naming_style.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

TEST_P(PythonFunctionTest, ClassifiesFunctionName) {
    EXPECT_EQ(NamingStyleMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().style));
}

TEST(NamingStyleMetric, ClassifiesBoundaryCases) {
    const auto style = [](std::string name) {
        return std::get<std::string>(NamingStyleMetric{}.Calculate(function::Function{.name = std::move(name)}).value);
    };
    EXPECT_EQ(style("HTTP"), "Unknown");
    EXPECT_EQ(style("_"), "Unknown");
    EXPECT_EQ(style("___"), "Unknown");
    EXPECT_EQ(style("foo2"), "Unknown");
    EXPECT_EQ(style("__init__"), "Snake Case");
    EXPECT_EQ(style("getHTTPResponse"), "Camel Case");
    EXPECT_EQ(style("HTTPResponse"), "Pascal Case");
}

}  // namespace analyser::metric::metric_impl
