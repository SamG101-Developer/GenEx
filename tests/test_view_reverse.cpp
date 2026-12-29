#include <gtest/gtest.h>

#include <algorithm>
#include <list>
#include <vector>

import genex.to_container;
import genex.views.drop;
import genex.views.filter;
import genex.views.reverse;
import genex.views.transform;

TEST(GenexViewsReverse, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::reverse
    | genex::to<std::vector>();
  const auto exp = std::vector{9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsReverse, MultliStage) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::transform([](const int i) { return i * 2; })
    | genex::views::filter([](const int i) { return i % 4 == 0; })
    | genex::to<std::vector>()
    | genex::views::reverse
    | genex::to<std::vector>();
  const auto exp = std::vector{16, 12, 8, 4, 0};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsReverse, RandomAccess) {
  auto vec = std::vector{0, 1, 2, 3, 4};
  const auto rng = vec | genex::views::reverse;
  const auto first = rng.begin();

  EXPECT_EQ(first[1], 3);
  EXPECT_EQ(*(first + 4), 0);
  EXPECT_EQ(*(rng.end() - 1), 0);
  EXPECT_EQ(rng.end() - first, 5);
  EXPECT_TRUE(first < first + 1);
  EXPECT_EQ(first + 5, rng.end());
}

TEST(GenexViewsReverse, Drop) {
  auto vec = std::vector{0, 1, 2, 3, 4};
  auto lst = std::list{0, 1, 2, 3, 4};
  const auto exp = std::vector{2, 1, 0};

  EXPECT_EQ(vec | genex::views::reverse | genex::views::drop(2) | genex::to<std::vector>(), exp);
  EXPECT_EQ(lst | genex::views::reverse | genex::views::drop(2) | genex::to<std::vector>(), exp);
  EXPECT_TRUE((vec | genex::views::reverse | genex::views::drop(9) | genex::to<std::vector>()).empty());
}

TEST(GenexViewsReverse, PrvalueElements) {
  auto vec = std::vector{0, 1, 2, 3, 4};
  const auto rng = vec
    | genex::views::transform([](const int i) { return i * 2; })
    | genex::views::reverse;

  EXPECT_EQ(rng.begin()[1], 6);
  EXPECT_EQ(rng | genex::views::reverse | genex::to<std::vector>(), (std::vector{0, 2, 4, 6, 8}));
}

TEST(GenexViewsReverse, SortThroughIterators) {
  auto vec = std::vector{3, 1, 4, 0, 2};
  const auto rng = vec | genex::views::reverse;
  std::sort(rng.begin(), rng.end());
  EXPECT_EQ(vec, (std::vector{4, 3, 2, 1, 0}));
}
