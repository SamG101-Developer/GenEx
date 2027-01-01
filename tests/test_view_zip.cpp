#include <gtest/gtest.h>
#include <iterator>
#include <list>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.reverse;
import genex.views.transform;
import genex.views.zip;

TEST(GenexViewsZip, VecInput) {
  auto vec1 = std::vector{0, 1, 2, 3, 4};
  auto vec2 = std::vector{5, 6, 7, 8, 9};

  const auto rng = vec1
    | genex::views::zip(vec2)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::tuple<int, int>>{{0, 5}, {1, 6}, {2, 7}, {3, 8}, {4, 9}};

  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(std::get < 0 > (rng[i]), std::get < 0 > (exp[i]));
    EXPECT_EQ(std::get < 1 > (rng[i]), std::get < 1 > (exp[i]));
  }
}

TEST(GenexViewsZip, VecInputDiffTypes) {
  auto vec1 = std::vector{0, 1, 2};
  auto vec2 = std::vector<std::string>{"a", "b", "c"};

  const auto rng = vec1
    | genex::views::zip(vec2)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::tuple<int, std::string>>{{0, "a"}, {1, "b"}, {2, "c"}};

  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(std::get < 0 > (rng[i]), std::get < 0 > (exp[i]));
    EXPECT_EQ(std::get < 1 > (rng[i]), std::get < 1 > (exp[i]));
  }
}

TEST(GenexViewsZip, VecNoPipe) {
  auto vec1 = std::vector{0, 1, 2};
  auto vec2 = std::vector{3, 4, 5};

  const auto rng = genex::views::zip(vec1, vec2)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::tuple<int, int>>{{0, 3}, {1, 4}, {2, 5}};

  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(std::get < 0 > (rng[i]), std::get < 0 > (exp[i]));
    EXPECT_EQ(std::get < 1 > (rng[i]), std::get < 1 > (exp[i]));
  }
}

TEST(GenexViewsZip, VecInputMulti) {
  auto vec1 = std::vector{0, 1, 2};
  auto vec2 = std::vector{3, 4, 5};
  auto vec3 = std::vector{6, 7, 8};

  const auto rng = genex::views::zip(vec1, vec2, vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::tuple<int, int, int>>{{0, 3, 6}, {1, 4, 7}, {2, 5, 8}};

  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(std::get < 0 > (rng[i]), std::get < 0 > (exp[i]));
    EXPECT_EQ(std::get < 1 > (rng[i]), std::get < 1 > (exp[i]));
    EXPECT_EQ(std::get < 2 > (rng[i]), std::get < 2 > (exp[i]));
  }
}

TEST(GenexViewsZip, VecInputTransform) {
  auto vec1 = std::vector{0, 1, 2, 3, 4};
  auto vec2 = std::vector{5, 6, 7, 8, 9};
  auto vec3 = std::vector{10, 11, 12, 13, 14};

  const auto transform = [](const int x) { return x * 2; };
  const auto rng = genex::views::zip(vec1 | genex::views::transform(transform),
                                     vec2 | genex::views::transform(transform), vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::tuple<int, int, int>>{
    {0, 10, 10}, {2, 12, 11}, {4, 14, 12}, {6, 16, 13}, {8, 18, 14}
  };

  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(std::get < 0 > (rng[i]), std::get < 0 > (exp[i]));
    EXPECT_EQ(std::get < 1 > (rng[i]), std::get < 1 > (exp[i]));
    EXPECT_EQ(std::get < 2 > (rng[i]), std::get < 2 > (exp[i]));
  }
}

// Having more starts than ends is a failed constraint, and not an error inside of one.
static_assert(not std::is_invocable_v<
  decltype(genex::views::zip), std::tuple<int*, int*>, std::tuple<int*>>);

// The longer range has to start from where the shorter one ends, or the wrong elements are paired up.
TEST(GenexViewsZip, ReversedWithDifferentLengths) {
  auto a = std::vector{1, 2, 3, 4};
  auto b = std::vector{5, 6};
  const auto ab = genex::views::zip(a, b) | genex::views::reverse | genex::to<std::vector>();
  EXPECT_EQ(ab, (std::vector<std::tuple<int, int>>{{2, 6}, {1, 5}}));
  const auto ba = genex::views::zip(b, a) | genex::views::reverse | genex::to<std::vector>();
  EXPECT_EQ(ba, (std::vector<std::tuple<int, int>>{{6, 2}, {5, 1}}));

  for (auto [x, y] : genex::views::zip(a, b) | genex::views::reverse) { x += y; }
  EXPECT_EQ(a, (std::vector{6, 8, 3, 4}));

  b.clear();
  EXPECT_TRUE((genex::views::zip(a, b) | genex::views::reverse | genex::to<std::vector>()).empty());
}

// A list's iterators can't say how far to go before the shortest range ends.
namespace {
  template <typename Rng>
  concept can_reverse = requires(Rng &rng) { rng | genex::views::reverse; };

  using zipped_lists = decltype(genex::views::zip(std::declval<std::list<int>&>(), std::declval<std::list<int>&>()));
  static_assert(std::bidirectional_iterator<decltype(std::declval<zipped_lists&>().begin())>);
  static_assert(not can_reverse<zipped_lists>);
}
