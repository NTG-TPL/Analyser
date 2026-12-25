#include "metric_accumulator_impl/average_accumulator.hpp"
#include "metric_accumulator_impl/sum_average_accumulator.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <type_traits>

namespace analyser::metric_accumulator::metric_accumulator_impl::test {

template <typename Accumulator>
class NumericAccumulatorTest : public testing::Test {
protected:
    Accumulator acc;

    void CheckResult(int sum, double average) const {
        if constexpr (std::is_same_v<Accumulator, SumAverageAccumulator>) {
            EXPECT_EQ(acc.Get().sum, sum);
            EXPECT_DOUBLE_EQ(acc.Get().average, average);
        } else {
            EXPECT_DOUBLE_EQ(acc.Get(), average);
        }
    }
};

using NumericTypes = testing::Types<AverageAccumulator, SumAverageAccumulator>;
TYPED_TEST_SUITE(NumericAccumulatorTest, NumericTypes);

TYPED_TEST(NumericAccumulatorTest, RequiresValues) { EXPECT_THROW(this->acc.Finalize(), std::runtime_error); }

TYPED_TEST(NumericAccumulatorTest, RejectsStrings) {
    EXPECT_THROW(this->acc.Accumulate({"metric", "bad"}), std::invalid_argument);
}

TYPED_TEST(NumericAccumulatorTest, RequiresFinalizationAfterEachChange) {
    auto &acc = this->acc;
    acc.Accumulate({"metric", 2});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    acc.Accumulate({"metric", 3});
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    this->CheckResult(5, 2.5);
}

TYPED_TEST(NumericAccumulatorTest, ResetClearsCountAndSum) {
    auto &acc = this->acc;
    acc.Accumulate({"metric", 3});
    acc.Finalize();
    acc.Reset();
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Accumulate({"metric", 5});
    acc.Finalize();
    this->CheckResult(5, 5);
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
