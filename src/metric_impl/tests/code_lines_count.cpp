#include "metric_impl/code_lines_count.hpp"

#include "metric_cases.hpp"

namespace analyser::metric::metric_impl {

INSTANTIATE_TEST_SUITE_P(PythonFiles, PythonFunctionTest, testing::ValuesIn(metric_cases), [](const auto &info) {
    const std::string filename = info.param.filename;
    return filename.substr(0, filename.rfind('.')) + "_" + info.param.function_name;
});

TEST_P(PythonFunctionTest, CountsBodyLinesWithoutCommentsOrBlanks) {
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(func).value, MetricResult::ValueType(GetParam().lines));
}

TEST(CodeLinesCountMetric, ExcludesMultilineSignature) {
    ExpectMetricValues(CodeLinesCountMetric{}, "multiline_signature.py", {{"add", 1}});
}

TEST(CodeLinesCountMetric, CountsHashInsideMultilineString) {
    ExpectMetricValues(CodeLinesCountMetric{}, "parameter_kinds.py", {{"variadic", 4}});
}

TEST(CodeLinesCountMetric, CountsSingleLineBody) {
    ExpectMetricValues(CodeLinesCountMetric{}, "single_line.py", {{"foo", 1}});
}

TEST(CodeLinesCountMetric, RejectsMissingSourceLines) {
    auto functions = function::FunctionExtractor{}.Get(file::File("simple.py"));
    ASSERT_EQ(functions.size(), 1);
    functions.front().source_lines.clear();
    EXPECT_THROW(CodeLinesCountMetric{}.Calculate(functions.front()), std::runtime_error);
}

}  // namespace analyser::metric::metric_impl
