#include <gtest/gtest.h>

#include <algorithm>
#include <list>
#include <vector>

import genex.to_container;
import genex.views.drop;
import genex.views.filter;
import genex.views.intersperse;
import genex.views.move_reverse;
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

namespace {
  template <typename Rng>
  concept can_reverse = requires(Rng &rng) { genex::views::reverse(rng); };

  template <typename Rng>
  concept can_move_reverse = requires(Rng &rng) { genex::views::move_reverse(rng); };

  using ints = std::vector<int>;
  using interspersed = decltype(genex::views::intersperse(std::declval<ints&>(), 0));
}

// Its iterators can go backwards, but its end is a sentinel, so there's nothing to start from. This has to be rejected by
// the constraints, where it used to be accepted and then fail to compile.
static_assert(can_reverse<ints> and can_move_reverse<ints>);
static_assert(not can_reverse<interspersed> and not can_move_reverse<interspersed>);

// These elements are made on the fly, so there is nothing for a reference to refer to.
TEST(GenexViewsReverse, MoveReversePrvalueElements) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec
    | genex::views::transform([](const int i) { return std::vector<int>(20, i); })
    | genex::views::move_reverse;
  static_assert(not std::is_reference_v<decltype(*rng.begin())>);
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{ints(20, 3), ints(20, 2), ints(20, 1)}));
}
