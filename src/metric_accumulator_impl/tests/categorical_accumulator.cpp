#include "metric_accumulator_impl/categorical_accumulator.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace analyser::metric_accumulator::metric_accumulator_impl::test {

struct CategoryCase {
    std::vector<std::string> values;
    std::unordered_map<std::string, int> counts;
};

class CategoryTest : public testing::TestWithParam<CategoryCase> {};

TEST_P(CategoryTest, CountsEachStyle) {
    CategoricalAccumulator acc;
    std::ranges::for_each(GetParam().values, [&acc](const auto &style) { acc.Accumulate({"style", style}); });
    acc.Finalize();
    EXPECT_EQ(acc.Get(), GetParam().counts);
}

INSTANTIATE_TEST_SUITE_P(Styles, CategoryTest,
                         testing::Values(CategoryCase{{}, {}}, CategoryCase{{"Unknown"}, {{"Unknown", 1}}},
                                         CategoryCase{{"Snake Case", "Snake Case"}, {{"Snake Case", 2}}},
                                         CategoryCase{{"Camel Case", "Unknown"}, {{"Camel Case", 1}, {"Unknown", 1}}},
                                         CategoryCase{{"Lower Case", "Pascal Case", "Lower Case"},
                                                      {{"Lower Case", 2}, {"Pascal Case", 1}}}));

TEST(CategoricalAccumulator, RejectsNumbers) {
    CategoricalAccumulator acc;
    EXPECT_THROW(acc.Accumulate({"style", 1}), std::invalid_argument);
}

TEST(CategoricalAccumulator, RequiresFinalizationAfterEachChange) {
    CategoricalAccumulator acc;
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    acc.Accumulate({"style", "Unknown"});
    EXPECT_THROW(acc.Get(), std::runtime_error);
}

TEST(CategoricalAccumulator, ResetClearsAllCategories) {
    CategoricalAccumulator acc;
    acc.Accumulate({"style", "Unknown"});
    acc.Finalize();
    acc.Reset();
    EXPECT_THROW(acc.Get(), std::runtime_error);
    acc.Finalize();
    EXPECT_TRUE(acc.Get().empty());
}

}  // namespace analyser::metric_accumulator::metric_accumulator_impl::test
