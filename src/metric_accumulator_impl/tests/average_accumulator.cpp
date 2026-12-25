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

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
