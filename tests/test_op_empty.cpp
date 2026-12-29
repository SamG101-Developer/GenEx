#include <gtest/gtest.h>

#include <vector>

import genex.operations.empty;
import genex.views.filter;

TEST(GenexOperationsEmpty, UnsizedView) {
  constexpr auto is_even = [](const int x) { return x % 2 == 0; };
  auto vec = std::vector{1, 3};
  EXPECT_TRUE(genex::operations::empty(vec | genex::views::filter(is_even)));
  vec.push_back(2);
  EXPECT_FALSE(genex::operations::empty(vec | genex::views::filter(is_even)));
}

TEST(GenexOperationsEmpty, StopsAtTheFirstElement) {
  auto vec = std::vector<int>(100, 2);
  auto calls = 0;
  EXPECT_FALSE(genex::operations::empty(
    vec | genex::views::filter([&calls](const int) { ++calls; return true; })));
  EXPECT_EQ(calls, 1);
}
