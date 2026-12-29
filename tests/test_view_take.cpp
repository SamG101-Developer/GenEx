#include <gtest/gtest.h>
#include <algorithm>
#include <deque>
#include <forward_list>
#include <list>
#include <vector>

import genex.to_container;
import genex.views.take;
import genex.views.take_last;
import genex.views.take_while;

TEST(GenexViewsTake, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take(4)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeLast, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take_last(4)
    | genex::to<std::vector>();
  const auto exp = std::vector{6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeWhile, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take_while([](auto x) { return x < 5; })
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeLast, EveryIteratorStrength) {
  const auto vec = std::vector{1, 2, 3, 4, 5};
  auto deq = std::deque<int>(vec.begin(), vec.end());
  auto lst = std::list<int>(vec.begin(), vec.end());
  auto fwd = std::forward_list<int>(vec.begin(), vec.end());

  for (auto n = 0; n < 8; ++n) {
    const auto exp = std::vector<int>(vec.end() - std::min(n, 5), vec.end());
    EXPECT_EQ(deq | genex::views::take_last(n) | genex::to<std::vector>(), exp);
    EXPECT_EQ(lst | genex::views::take_last(n) | genex::to<std::vector>(), exp);
    EXPECT_EQ(fwd | genex::views::take_last(n) | genex::to<std::vector>(), exp);
  }
}
