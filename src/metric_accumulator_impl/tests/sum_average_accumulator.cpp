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

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
