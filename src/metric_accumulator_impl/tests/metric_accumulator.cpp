#include "metric_accumulator_impl/accumulators.hpp"

#include <gtest/gtest.h>

namespace analyser::metric_accumulator::metric_accumulator_impl::test {

TEST(MetricsAccumulator, RoutesByNameAndResetsEveryAccumulator) {
    MetricsAccumulator metrics;
    metrics.RegisterAccumulator("style", std::make_unique<CategoricalAccumulator>());
    metrics.RegisterAccumulator("lines", std::make_unique<SumAverageAccumulator>());
    metrics.AccumulateNextFunctionResults({{"lines", 2}, {"style", "Unknown"}});
    metrics.AccumulateNextFunctionResults({{"style", "Unknown"}, {"lines", 5}});
    const auto &lines = metrics.GetFinalizedAccumulator<SumAverageAccumulator>("lines");
    const auto &style = metrics.GetFinalizedAccumulator<CategoricalAccumulator>("style");
    EXPECT_EQ(lines.Get().sum, 7);
    EXPECT_EQ(style.Get().at("Unknown"), 2);
    metrics.ResetAccumulators();
    EXPECT_THROW(lines.Get(), std::runtime_error);
    EXPECT_THROW(style.Get(), std::runtime_error);
}

TEST(MetricsAccumulator, RejectsMissingMetric) {
    MetricsAccumulator metrics;
    EXPECT_THROW(metrics.AccumulateNextFunctionResults({{"missing", 2}}), std::runtime_error);
    EXPECT_THROW(metrics.GetFinalizedAccumulator<AverageAccumulator>("missing"), std::runtime_error);
}

TEST(MetricsAccumulator, RejectsWrongAccumulatorType) {
    MetricsAccumulator metrics;
    metrics.RegisterAccumulator("style", std::make_unique<CategoricalAccumulator>());
    EXPECT_THROW(metrics.GetFinalizedAccumulator<AverageAccumulator>("style"), std::invalid_argument);
}

TEST(MetricsAccumulator, RejectsNullAccumulator) {
    MetricsAccumulator metrics;
    EXPECT_THROW(metrics.RegisterAccumulator("lines", std::unique_ptr<AverageAccumulator>{}), std::invalid_argument);
}

TEST(MetricsAccumulator, DuplicateRegistrationPreservesOriginalAccumulatorAndValues) {
    MetricsAccumulator metrics;
    metrics.RegisterAccumulator("lines", std::make_unique<SumAverageAccumulator>());
    metrics.AccumulateNextFunctionResults({{"lines", 3}});
    metrics.RegisterAccumulator("lines", std::make_unique<AverageAccumulator>());
    EXPECT_EQ(metrics.GetFinalizedAccumulator<SumAverageAccumulator>("lines").Get().sum, 3);
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
