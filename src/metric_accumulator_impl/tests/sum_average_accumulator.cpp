#include "metric_accumulator_impl/sum_average_accumulator.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace analyser::metric_accumulator::metric_accumulator_impl::test {

struct SumAverageCase {
    std::vector<int> values;
    SumAverageAccumulator::SumAverage expected;
};

class SumAverageTest : public testing::TestWithParam<SumAverageCase> {};

TEST_P(SumAverageTest, ComputesBothResults) {
    SumAverageAccumulator acc;
    std::ranges::for_each(GetParam().values, [&acc](int value) { acc.Accumulate({"lines", value}); });
    acc.Finalize();
    EXPECT_EQ(acc.Get(), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(Lines, SumAverageTest,
                         testing::Values(SumAverageCase{{0}, {0, 0}}, SumAverageCase{{7}, {7, 7}},
                                         SumAverageCase{{3, 4}, {7, 3.5}}, SumAverageCase{{2, 2, 5}, {9, 3}}));

TEST(SumAverageAccumulator, RequiresValues) {
    SumAverageAccumulator acc;
    EXPECT_THROW(acc.Finalize(), std::runtime_error);
}

TEST(SumAverageAccumulator, RejectsStrings) {
    SumAverageAccumulator acc;
    EXPECT_THROW(acc.Accumulate({"lines", "bad"}), std::runtime_error);
}

TEST(SumAverageAccumulator, RequiresFinalizationAfterEachChange) {
    SumAverageAccumulator acc;
    acc.Accumulate({"lines", 2});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    acc.Accumulate({"lines", 3});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    EXPECT_EQ(acc.Get().sum, 5);
    EXPECT_DOUBLE_EQ(acc.Get().average, 2.5);
}

TEST(SumAverageAccumulator, ResetClearsCountAndSum) {
    SumAverageAccumulator acc;
    acc.Accumulate({"lines", 3});
    acc.Finalize();
    acc.Reset();
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Accumulate({"lines", 2});
    acc.Finalize();
    EXPECT_EQ(acc.Get().sum, 2);
    EXPECT_DOUBLE_EQ(acc.Get().average, 2);
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
