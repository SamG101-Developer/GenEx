#include <gtest/gtest.h>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <deque>
#include <list>
#include <tuple>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.chunk;
import genex.views.concat;
import genex.views.filter;
import genex.views.reverse;
import genex.views.transform;

TEST(GenexViewsConcat, VecInput) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};

  const auto rng = genex::views::concat(vec1, vec2)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsConcat, VecInputMulti) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};
  auto vec3 = std::vector{10, 11};

  const auto rng = genex::views::concat(vec1, vec2, vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsConcat, VecInputMulti2) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};
  auto vec3 = std::vector{10, 11};

  const auto rng = genex::views::concat(vec1, vec2, vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  EXPECT_EQ(rng, exp);
}

// These can't be given a capacity up front, unlike a vector.
TEST(GenexViewsConcat, IntoContainersWithoutReserve) {
  auto vec1 = std::vector{1, 2};
  auto vec2 = std::vector{3};
  const auto rng = genex::views::concat(vec1, vec2);
  EXPECT_EQ(rng | genex::to<std::deque>(), (std::deque{1, 2, 3}));
  EXPECT_EQ(rng | genex::to<std::list>(), (std::list{1, 2, 3}));
}

// Having more starts than ends is a failed constraint, and not an error inside of one.
static_assert(not std::is_invocable_v<
  decltype(genex::views::concat), std::tuple<int*, int*>, std::tuple<int*>>);

// Jumps between every pair of positions, with empty ranges everywhere that one could be.
TEST(GenexViewsConcat, RandomAccess) {
  auto none = std::vector<int>();
  auto a = std::vector{0, 1, 2};
  auto b = std::vector{3};
  auto c = std::vector{4, 5};
  const auto rng = genex::views::concat(none, a, none, none, b, c, none);
  static_assert(std::random_access_iterator<decltype(rng.begin())>);
  ASSERT_EQ(rng.end() - rng.begin(), 6);

  for (auto from = 0; from <= 6; ++from) {
    for (auto to = 0; to <= 6; ++to) {
      const auto start = rng.begin() + from;
      auto it = start;
      it += to - from;
      EXPECT_TRUE(it == rng.begin() + to) << from << " to " << to;
      EXPECT_EQ(it - start, to - from);
      EXPECT_EQ(it < start, to < from);
      if (to < 6) {
        EXPECT_EQ(*it, to);
        EXPECT_EQ(start[to - from], to);
      }
    }
  }
}

TEST(GenexViewsConcat, SortThroughIterators) {
  auto a = std::vector{5, 1, 4};
  auto b = std::vector{0, 3, 2};
  const auto rng = genex::views::concat(a, b);
  std::sort(rng.begin(), rng.end());
  EXPECT_EQ(a, (std::vector{0, 1, 2}));
  EXPECT_EQ(b, (std::vector{3, 4, 5}));
}

TEST(GenexViewsConcat, Reversed) {
  auto none = std::list<int>();
  auto a = std::vector{1, 2};
  auto b = std::list{3, 4};
  const auto reversed = [](auto view) { return view | genex::views::reverse | genex::to<std::vector>(); };
  EXPECT_EQ(reversed(genex::views::concat(a, a)), (std::vector{2, 1, 2, 1}));
  EXPECT_EQ(reversed(genex::views::concat(none, a, none, b, none)), (std::vector{4, 3, 2, 1}));
  EXPECT_TRUE(reversed(genex::views::concat(none, none)).empty());

  const auto odd = b | genex::views::filter([](const int x) { return x % 2 == 1; });
  EXPECT_EQ(reversed(genex::views::concat(a, odd)), (std::vector{3, 2, 1}));
}

// An element that has to be converted isn't there to be referred to, which only legacy algorithms mind.
TEST(GenexViewsConcat, MixedTypes) {
  auto a = std::vector{1, 2};
  auto b = std::vector{3L, 4L};
  const auto rng = genex::views::concat(a, b);
  using iter_t = decltype(rng.begin());
  static_assert(std::same_as<decltype(*rng.begin()), long>);
  static_assert(std::random_access_iterator<iter_t>);
  static_assert(std::same_as<std::iterator_traits<iter_t>::iterator_category, std::input_iterator_tag>);
  EXPECT_EQ(rng.begin()[2], 3);
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1L, 2L, 3L, 4L}));
}

TEST(GenexViewsConcat, ChunksAcrossTheJoin) {
  auto a = std::vector{1, 2, 3};
  auto b = std::vector{4, 5};
  auto chunks = std::vector<std::vector<int>>();
  for (auto chunk : genex::views::concat(a, b) | genex::views::chunk(2)) {
    chunks.push_back(chunk | genex::to<std::vector>());
  }
  EXPECT_EQ(chunks, (std::vector<std::vector<int>>{{1, 2}, {3, 4}, {5}}));
}
