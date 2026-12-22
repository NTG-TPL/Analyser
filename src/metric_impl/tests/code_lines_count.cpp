#include "metric_impl/code_lines_count.hpp"

#include <gtest/gtest.h>

#include "file.hpp"

namespace analyser::metric::metric_impl {

TEST(CodeLinesCountMetric, CountsBodyOnSameLineAsDeclaration) {
    const auto functions = function::FunctionExtractor{}.Get(file::File("single_line.py"));
    ASSERT_EQ(functions.size(), 1);
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(1));
}

TEST(CodeLinesCountMetric, ExcludesMultilineSignature) {
    const auto functions = function::FunctionExtractor{}.Get(file::File("multiline_signature.py"));
    ASSERT_EQ(functions.size(), 1);
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(1));
}

TEST(CodeLinesCountMetric, SkipsCommentsAndBlankLines) {
    function::FunctionExtractor extractor;
    const auto functions = extractor.Get(file::File("comments.py"));
    ASSERT_EQ(functions.size(), 1);
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(3));
}

TEST(CodeLinesCountMetric, CountsMultilineStatementIncludingClosingDelimiter) {
    function::FunctionExtractor extractor;
    const auto functions = extractor.Get(file::File("many_lines.py"));
    ASSERT_EQ(functions.size(), 1);
    EXPECT_EQ(CodeLinesCountMetric{}.Calculate(functions.front()).value, MetricResult::ValueType(11));
}

}  // namespace analyser::metric::metric_impl
