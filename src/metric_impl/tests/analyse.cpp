#include "analyse.hpp"

#include <gtest/gtest.h>

#include "metric_accumulator_impl/average_accumulator.hpp"
#include "metric_impl/parameters_count.hpp"

namespace analyser::test {

using metric::metric_impl::CountParametersMetric;
using metric_accumulator::metric_accumulator_impl::AverageAccumulator;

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

TEST(Analysis, EmptyInputHasNoGroups) {
    const auto analysis = AnalyseFunctions({}, {});
    EXPECT_TRUE(analysis.empty());
    EXPECT_TRUE(SplitByClasses(analysis).empty());
    EXPECT_TRUE(SplitByFiles(analysis).empty());
}

TEST(Analysis, RejectsNullMetric) {
    metric::MetricExtractor metrics;
    EXPECT_THROW(metrics.RegisterMetric(nullptr), std::runtime_error);
}

TEST(Analysis, ReportsMissingFilename) {
    try {
        AnalyseFunctions({"missing.py"}, {});
        FAIL() << "Expected an exception";
    } catch (const std::invalid_argument &error) {
        EXPECT_NE(std::string_view(error.what()).find("missing.py"), std::string_view::npos);
    }
}

}  // namespace analyser::test
