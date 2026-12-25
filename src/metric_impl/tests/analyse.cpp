#include "analyse.hpp"

#include <gtest/gtest.h>

#include "ast_node.hpp"
#include "metric_accumulator_impl/average_accumulator.hpp"
#include "metric_impl/naming_style.hpp"
#include "metric_impl/parameters_count.hpp"

namespace analyser::test {

using metric::metric_impl::CountParametersMetric;
using metric_accumulator::metric_accumulator_impl::AverageAccumulator;

TEST(MetricExtractor, PreservesRegistrationOrder) {
    using metric::metric_impl::NamingStyleMetric;
    metric::MetricExtractor metrics;
    metrics.RegisterMetric(std::make_unique<CountParametersMetric>());
    metrics.RegisterMetric(std::make_unique<NamingStyleMetric>());

    const auto results = metrics.Get(function::Function{.name = "example"});
    ASSERT_EQ(results.size(), 2);
    EXPECT_EQ(results[0].metric_name, CountParametersMetric::kName);
    EXPECT_EQ(results[1].metric_name, NamingStyleMetric::kName);
}

TEST(Analysis, PreservesFileOrderAndAggregatesEachGroup) {
    metric::MetricExtractor metrics;
    metrics.RegisterMetric(std::make_unique<CountParametersMetric>());
    const auto analysis = AnalyseFunctions({"parameter_kinds.py", "simple.py"}, metrics);
    ASSERT_EQ(analysis.size(), 3);
    auto files = SplitByFiles(analysis);
    ASSERT_EQ(rs::distance(files), 2);
    const auto first = files.front();
    EXPECT_EQ(first.front().first.filename, "parameter_kinds.py");
    EXPECT_EQ(first.size(), 2);
    EXPECT_EQ((*std::next(files.begin())).front().first.filename, "simple.py");

    metric_accumulator::MetricsAccumulator accumulator;
    const auto &name = CountParametersMetric::kName;
    accumulator.RegisterAccumulator(name, std::make_unique<AverageAccumulator>());
    AccumulateFunctionAnalysis(first, accumulator);
    EXPECT_DOUBLE_EQ(accumulator.GetFinalizedAccumulator<AverageAccumulator>(name).Get(), 4.5);
    accumulator.ResetAccumulators();
    AccumulateFunctionAnalysis(analysis, accumulator);
    EXPECT_DOUBLE_EQ(accumulator.GetFinalizedAccumulator<AverageAccumulator>(name).Get(), 3.0);
}

TEST(Analysis, ExcludesFreeFunctionsAndSeparatesSameNamedClassesAcrossFiles) {
    const auto analysis = AnalyseFunctions({"parameter_kinds.py", "./parameter_kinds.py"}, {});
    auto classes = SplitByClasses(analysis);
    ASSERT_EQ(rs::distance(classes), 2);
    rs::for_each(classes, [](const auto &group) {
        ASSERT_EQ(rs::distance(group), 1);
        EXPECT_EQ(group.front().first.class_name, "Example");
        EXPECT_EQ(group.front().first.name, "method");
    });
}

TEST(Analysis, SeparatesClassesWithNamesOnContinuationLines) {
    const auto analysis = AnalyseFunctions({"multiline_classes.py"}, {});
    ASSERT_EQ(analysis.size(), 2);
    EXPECT_EQ(analysis.front().first.class_name, "Box");
    EXPECT_EQ(analysis.back().first.class_name, "Item");
    EXPECT_EQ(analysis.front().first.name, "size");
    EXPECT_EQ(analysis.back().first.name, "price");
    auto classes = SplitByClasses(analysis);
    EXPECT_EQ(rs::distance(classes), 2);
}

TEST(Analysis, GroupsOuterMethodsBeforeNestedClasses) {
    const auto analysis = AnalyseFunctions({"nested_classes.py"}, {});
    ASSERT_EQ(analysis.size(), 5);
    EXPECT_FALSE(analysis.back().first.class_name.has_value());
    EXPECT_EQ(analysis.back().first.name, "standalone");

    auto groups = SplitByClasses(analysis);
    ASSERT_EQ(rs::distance(groups), 3);
    const auto outer = groups.front();
    ASSERT_EQ(rs::distance(outer), 2);
    EXPECT_EQ(outer.front().first.class_name, "Outer");
    EXPECT_EQ(outer.front().first.name, "before");
    EXPECT_EQ(outer.back().first.name, "outside");
    EXPECT_EQ(analysis[2].first.class_name, "Outer.Inner");
    EXPECT_EQ(analysis[3].first.class_name, "Other.Inner");
    EXPECT_EQ(analysis[2].first.name, "inside");
    EXPECT_EQ(analysis[3].first.name, "another");
}

TEST(Analysis, EmptyPythonFileHasNoFunctions) { EXPECT_TRUE(AnalyseFunctions({"empty.py"}, {}).empty()); }

TEST(Analysis, ExcludesTabBeforeClassColonFromClassName) {
    const auto analysis = AnalyseFunctions({"signature_branch.py"}, {});
    ASSERT_EQ(analysis.size(), 1);
    EXPECT_EQ(analysis.front().first.class_name, "Box");
}

TEST(AstParsing, PreservesChildrenOfUnknownNodes) {
    const auto nodes = ReadAstNodes("extra: (future_node [0, 0] - [0, 5]\n"
                                    "  name: (identifier [0, 1] - [0, 4]))");
    ASSERT_EQ(nodes.size(), 2);
    EXPECT_EQ(nodes.front().type, NodeType::Unknown);
    EXPECT_EQ(nodes.front().field, NodeField::Unknown);
    EXPECT_EQ(AstSubtree(nodes).size(), 2);
    EXPECT_EQ(nodes.back().type, NodeType::Identifier);
    EXPECT_EQ(nodes.back().field, NodeField::Name);
}

TEST(AstParsing, AcceptsCompactCoordinates) {
    const auto node = ParseAstNode("(identifier [1,4] - [2,8])");
    ASSERT_TRUE(node.has_value());
    EXPECT_EQ(node->start_line, 1);
    EXPECT_EQ(node->start_column, 4);
    EXPECT_EQ(node->end_line, 2);
    EXPECT_EQ(node->end_column, 8);
}

TEST(AstParsing, RejectsInvalidCoordinates) {
    EXPECT_THROW(ParseAstColumn("12", std::string_view::npos), std::invalid_argument);
    EXPECT_THROW(ToInt("12x"), std::invalid_argument);
    EXPECT_THROW(ReadAstNodes("(module [0, x] - [1, 0])"), std::invalid_argument);
    EXPECT_THROW(ReadAstNodes("(module [0, ] - [1, 0])"), std::invalid_argument);
}

TEST(AstParsing, RejectsTruncatedAst) { EXPECT_THROW(ReadAstNodes("(function_definition"), std::runtime_error); }

TEST(Analysis, EmptyInputHasNoGroups) {
    const auto analysis = AnalyseFunctions({}, {});
    EXPECT_TRUE(analysis.empty());
    EXPECT_TRUE(SplitByClasses(analysis).empty());
    EXPECT_TRUE(SplitByFiles(analysis).empty());
}

TEST(Analysis, RejectsNullMetric) {
    metric::MetricExtractor metrics;
    EXPECT_THROW(metrics.RegisterMetric(nullptr), std::invalid_argument);
}

TEST(Analysis, ReportsMissingFilename) {
    try {
        AnalyseFunctions({"missing.py"}, {});
        FAIL() << "Expected an exception";
    } catch (const std::runtime_error &error) {
        EXPECT_NE(std::string_view(error.what()).find("missing.py"), std::string_view::npos);
    }
}

}  // namespace analyser::test
