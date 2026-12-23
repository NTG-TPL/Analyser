#include "metric_accumulator_impl/average_accumulator.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace analyser::metric_accumulator::metric_accumulator_impl::test {

struct AverageCase {
    std::vector<int> values;
    double average;
};

class AverageTest : public testing::TestWithParam<AverageCase> {};

TEST_P(AverageTest, ComputesMean) {
    AverageAccumulator acc;
    std::ranges::for_each(GetParam().values, [&acc](int value) { acc.Accumulate({"parameters", value}); });
    acc.Finalize();
    EXPECT_DOUBLE_EQ(acc.Get(), GetParam().average);
}

INSTANTIATE_TEST_SUITE_P(Parameters, AverageTest,
                         testing::Values(AverageCase{{0}, 0}, AverageCase{{7}, 7}, AverageCase{{0, 3}, 1.5},
                                         AverageCase{{2, 2, 2, 6}, 3}));

TEST(AverageAccumulator, RequiresValues) {
    AverageAccumulator acc;
    EXPECT_THROW(acc.Finalize(), std::runtime_error);
}

TEST(AverageAccumulator, RejectsStrings) {
    AverageAccumulator acc;
    EXPECT_THROW(acc.Accumulate({"parameters", "bad"}), std::runtime_error);
}

TEST(AverageAccumulator, RequiresFinalizationAfterEachChange) {
    AverageAccumulator acc;
    acc.Accumulate({"parameters", 1});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    acc.Accumulate({"parameters", 2});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    EXPECT_DOUBLE_EQ(acc.Get(), 1.5);
}

TEST(AverageAccumulator, ResetClearsCountAndSum) {
    AverageAccumulator acc;
    acc.Accumulate({"parameters", 3});
    acc.Finalize();
    acc.Reset();
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Accumulate({"parameters", 5});
    acc.Finalize();
    EXPECT_DOUBLE_EQ(acc.Get(), 5);
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
