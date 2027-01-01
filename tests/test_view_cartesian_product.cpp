#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <iterator>
#include <list>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.cartesian_product;
import genex.views.filter;
import genex.views.generate;
import genex.views.iota;
import genex.views.take;
import genex.views.transform;

namespace {
  using pairs = std::vector<std::tuple<int, int>>;
}

TEST(GenexViewsCartesianProduct, LastRangeChangesFastest) {
  auto a = std::vector{1, 2};
  auto b = std::vector{3, 4, 5};
  const auto rng = genex::views::cartesian_product(a, b) | genex::to<std::vector>();
  EXPECT_EQ(rng, (pairs{{1, 3}, {1, 4}, {1, 5}, {2, 3}, {2, 4}, {2, 5}}));
}

TEST(GenexViewsCartesianProduct, Piped) {
  auto a = std::vector{1, 2};
  auto b = std::vector{3, 4};
  const auto rng = a | genex::views::cartesian_product(b) | genex::to<std::vector>();
  EXPECT_EQ(rng, (pairs{{1, 3}, {1, 4}, {2, 3}, {2, 4}}));
}

TEST(GenexViewsCartesianProduct, FromIterators) {
  auto a = std::vector{1, 2};
  auto b = std::vector{3, 4};
  const auto rng = genex::views::cartesian_product(
    std::make_tuple(a.begin(), b.begin()), std::make_tuple(a.end(), b.end()));
  EXPECT_EQ(rng | genex::to<std::vector>(), (pairs{{1, 3}, {1, 4}, {2, 3}, {2, 4}}));
}

TEST(GenexViewsCartesianProduct, MatchesNestedLoops) {
  auto a = std::vector{1, 2, 3};
  auto b = std::list<std::string>{"x", "y"};
  auto c = std::array{'a', 'b', 'c', 'd'};

  auto exp = std::vector<std::tuple<int, std::string, char>>();
  for (const auto x : a) {
    for (const auto &y : b) {
      for (const auto z : c) { exp.emplace_back(x, y, z); }
    }
  }
  EXPECT_EQ(genex::views::cartesian_product(a, b, c) | genex::to<std::vector>(), exp);
}

TEST(GenexViewsCartesianProduct, AnyEmptyRangeMakesItEmpty) {
  auto some = std::vector{1, 2};
  auto none = std::vector<int>{};
  const auto is_empty = [](const auto &rng) { return rng.begin() == rng.end() and rng.size() == 0; };

  EXPECT_TRUE(is_empty(genex::views::cartesian_product(none, some)));
  EXPECT_TRUE(is_empty(genex::views::cartesian_product(some, none)));
  EXPECT_TRUE(is_empty(genex::views::cartesian_product(none, none)));
  EXPECT_TRUE(is_empty(genex::views::cartesian_product(some, none, some)));
  EXPECT_TRUE(is_empty(genex::views::cartesian_product(some, some, none)));
}

TEST(GenexViewsCartesianProduct, ElementsAreReferences) {
  auto a = std::vector{1, 2};
  auto b = std::vector{10, 20};
  const auto rng = genex::views::cartesian_product(a, b);
  static_assert(std::is_same_v<decltype(*rng.begin()), std::tuple<int&, int&>>);

  for (auto [x, y] : rng) { x += y; }
  EXPECT_EQ(a, (std::vector{31, 32}));
}

TEST(GenexViewsCartesianProduct, CanBeWalkedAgain) {
  auto a = std::vector{1, 2};
  auto b = std::vector{3, 4};
  const auto rng = genex::views::cartesian_product(a, b);
  static_assert(std::forward_iterator<decltype(rng.begin())>);

  auto it = rng.begin();
  const auto copy = it;
  EXPECT_TRUE(it == copy);
  for (auto i = 0; i < 3; ++i) { ++it; }
  EXPECT_FALSE(it == copy);
  EXPECT_EQ(*copy, (std::tuple{1, 3}));
  EXPECT_EQ(*it, (std::tuple{2, 4}));
}

// Only the first range gets by with a single pass.
TEST(GenexViewsCartesianProduct, FirstRangeCanBeInputOnly) {
  auto next = 0;
  auto b = std::vector{7, 8};
  const auto rng = genex::views::generate_n([&next] { return next++; }, 2)
    | genex::views::cartesian_product(b);
  static_assert(not std::forward_iterator<decltype(rng.begin())>);
  EXPECT_EQ(rng | genex::to<std::vector>(), (pairs{{0, 7}, {0, 8}, {1, 7}, {1, 8}}));
  EXPECT_EQ(next, 2);
}

TEST(GenexViewsCartesianProduct, LaterRangesCannotBeInputOnly) {
  auto a = std::vector{1, 2};
  auto evens = a | genex::views::filter([](const int x) { return x % 2 == 0; });
  using fn_t = decltype(genex::views::cartesian_product);
  static_assert(std::is_invocable_v<fn_t, decltype((evens)), decltype((a))>);
  static_assert(not std::is_invocable_v<fn_t, decltype((a)), decltype((evens))>);
}

TEST(GenexViewsCartesianProduct, FirstRangeCanBeEndless) {
  auto b = std::vector{1, 2};
  const auto rng = genex::views::generate([next = 0]() mutable { return next++; })
    | genex::views::cartesian_product(b)
    | genex::views::take(5)
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (pairs{{0, 1}, {0, 2}, {1, 1}, {1, 2}, {2, 1}}));
}

TEST(GenexViewsCartesianProduct, OverOtherViews) {
  auto a = std::vector{1, 2};
  const auto twice = [](const int x) { return x * 2; };
  const auto rng = genex::views::cartesian_product(a | genex::views::transform(twice), genex::views::iota(0, 2))
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (pairs{{2, 0}, {2, 1}, {4, 0}, {4, 1}}));
}

TEST(GenexViewsCartesianProduct, RvaluesOutliveTheStatement) {
  auto rng = std::vector{1, 2} | genex::views::cartesian_product(std::vector{3, 4});
  EXPECT_EQ(rng | genex::to<std::vector>(), (pairs{{1, 3}, {1, 4}, {2, 3}, {2, 4}}));
}

// Collecting uses nested loops over values that are cheap to copy, and short last ranges are collected differently.
TEST(GenexViewsCartesianProduct, CollectsTheSameAsIterating) {
  const auto check = [](const auto &rng) {
    auto exp = std::vector<typename decltype(rng.begin())::value_type>();
    for (auto &&x : rng) { exp.emplace_back(x); }
    EXPECT_EQ(rng | genex::to<std::vector>(), exp);
    EXPECT_EQ(exp.size(), rng.size());
  };
  const auto ints = [](const int count) { return genex::views::iota(0, count) | genex::to<std::vector>(); };

  for (const auto count : {0, 1, 2, 3, 4, 5, 7, 8, 9, 16, 33}) {
    const auto inner = ints(count);
    const auto two = ints(2);
    const auto three = ints(3);
    check(genex::views::cartesian_product(three, inner));
    check(genex::views::cartesian_product(inner, three));
    check(genex::views::cartesian_product(two, three, inner));
    check(genex::views::cartesian_product(two, inner, three));
  }
}

TEST(GenexViewsCartesianProduct, CollectsMixedTypes) {
  const auto a = std::vector<char>{'a', 'b'};
  const auto b = std::vector<double>{0.5, 1.5, 2.5, 3.5, 4.5};
  const auto c = std::vector<bool>{true, false, true, true, false, true};
  const auto rng = genex::views::cartesian_product(a, b, c) | genex::to<std::vector>();

  auto exp = std::vector<std::tuple<char, double, bool>>();
  for (const auto x : a) {
    for (const auto y : b) {
      for (const auto z : c) { exp.emplace_back(x, y, z); }
    }
  }
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsCartesianProduct, AppendsToWhatIsThere) {
  const auto a = std::vector{1, 2};
  for (const auto count : {1, 4, 5, 6, 7, 20}) {
    const auto inner = genex::views::iota(0, count) | genex::to<std::vector>();
    const auto rng = genex::views::cartesian_product(a, inner);
    auto exp = pairs{{0, 0}};
    for (const auto x : a) { for (const auto y : inner) { exp.emplace_back(x, y); } }

    auto out = pairs{{0, 0}};
    rng.append_to(out);
    EXPECT_EQ(out, exp);
  }
}

TEST(GenexViewsCartesianProduct, CollectsIntoContainersWithoutReserve) {
  const auto a = std::vector{1, 2};
  const auto b = std::vector{3, 4, 5, 6};
  const auto exp = genex::views::cartesian_product(a, b) | genex::to<std::vector>();
  EXPECT_EQ(genex::views::cartesian_product(a, b) | genex::to<std::list>(), std::list(exp.begin(), exp.end()));
}

static_assert([] {
  const auto a = std::array{1, 2};
  const auto b = std::array{1, 2, 3, 4, 5, 6, 7};
  return (genex::views::cartesian_product(a, b) | genex::to<std::vector>()).size();
}() == 14);

static_assert([] {
  const auto a = std::array{1, 2, 3};
  const auto b = std::array{10, 20};
  auto total = 0;
  for (const auto [x, y] : genex::views::cartesian_product(a, b)) { total += x * y; }
  return total;
}() == 180);
