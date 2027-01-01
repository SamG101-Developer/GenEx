#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <iterator>
#include <list>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.filter;
import genex.views.flat_map;
import genex.views.iota;
import genex.views.join;
import genex.views.take;
import genex.views.transform;

namespace {
  constexpr auto copies = [](const int n) { return std::vector<int>(static_cast<std::size_t>(n), n); };

  struct team {
    std::string name;
    std::vector<int> scores;
  };

  template <typename Rng>
  auto walk(Rng &&rng) -> std::vector<int> {
    auto out = std::vector<int>();
    for (const auto &x : rng) { out.push_back(x); }
    return out;
  }
}

TEST(GenexViewsFlatMap, InnerContainersByValue) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec | genex::views::flat_map(copies);
  const auto exp = std::vector{1, 2, 2, 3, 3, 3};
  EXPECT_EQ(walk(rng), exp);
  EXPECT_EQ(rng | genex::to<std::vector>(), exp);
}

TEST(GenexViewsFlatMap, InnerViews) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec | genex::views::flat_map([](const int n) { return genex::views::iota(0, n); });
  const auto exp = std::vector{0, 0, 1, 0, 1, 2};
  EXPECT_EQ(walk(rng), exp);
  EXPECT_EQ(rng | genex::to<std::vector>(), exp);
}

TEST(GenexViewsFlatMap, InnerRangesByReferenceAreNotCopied) {
  auto teams = std::vector<team>{{"a", {1, 2}}, {"b", {}}, {"c", {3}}};
  const auto rng = teams | genex::views::flat_map(&team::scores);
  static_assert(std::is_same_v<decltype(*rng.begin()), int&>);
  static_assert(std::forward_iterator<decltype(rng.begin())>);

  for (auto &x : rng) { x *= 10; }
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{10, 20, 30}));
  EXPECT_EQ(teams[0].scores, (std::vector{10, 20}));
}

TEST(GenexViewsFlatMap, Projection) {
  auto teams = std::vector<team>{{"a", {1, 2}}, {"b", {3}}};
  const auto doubled = [](const std::vector<int> &xs) { return std::array{xs.front(), xs.back()}; };
  const auto exp = std::vector{1, 2, 3, 3};
  EXPECT_EQ(teams | genex::views::flat_map(doubled, &team::scores) | genex::to<std::vector>(), exp);
  EXPECT_EQ(genex::views::flat_map(teams, doubled, &team::scores) | genex::to<std::vector>(), exp);
}

TEST(GenexViewsFlatMap, FromIterators) {
  auto vec = std::vector{1, 2};
  EXPECT_EQ(
    genex::views::flat_map(vec.begin(), vec.end(), copies) | genex::to<std::vector>(), (std::vector{1, 2, 2}));
}

TEST(GenexViewsFlatMap, EmptyOuterAndInnerRanges) {
  auto none = std::vector<int>{};
  EXPECT_TRUE(walk(none | genex::views::flat_map(copies)).empty());
  EXPECT_TRUE((none | genex::views::flat_map(copies) | genex::to<std::vector>()).empty());

  auto zeros = std::vector{0, 0, 0};
  EXPECT_TRUE(walk(zeros | genex::views::flat_map(copies)).empty());
  EXPECT_TRUE((zeros | genex::views::flat_map(copies) | genex::to<std::vector>()).empty());

  auto mixed = std::vector{0, 2, 0, 0, 1, 0};
  EXPECT_EQ(walk(mixed | genex::views::flat_map(copies)), (std::vector{2, 2, 1}));
}

// The lengths go either side of where an inner range is added all at once.
TEST(GenexViewsFlatMap, CollectingMatchesIterating) {
  auto sizes = std::vector{0, 1, 7, 8, 9, 0, 100, 3};
  const auto rng = sizes | genex::views::flat_map(copies);
  const auto exp = walk(rng);
  EXPECT_EQ(rng | genex::to<std::vector>(), exp);
  EXPECT_EQ(rng | genex::to<std::list>(), std::list<int>(exp.begin(), exp.end()));
  EXPECT_EQ(rng | genex::to<std::set>(), std::set<int>(exp.begin(), exp.end()));
  EXPECT_EQ(rng | genex::to<std::vector<long>>(), std::vector<long>(exp.begin(), exp.end()));
  EXPECT_EQ(sizes | genex::views::transform(copies) | genex::views::join | genex::to<std::vector>(), exp);
}

TEST(GenexViewsFlatMap, IntoAString) {
  auto vec = std::vector{1, 10, 0, 3};
  const auto letters = [](const int n) {
    return std::string(static_cast<std::size_t>(n), static_cast<char>('a' + n));
  };
  const auto rng = vec | genex::views::flat_map(letters) | genex::to<std::string>();
  EXPECT_EQ(rng, "b" + std::string(10, 'k') + "ddd");
}

// Knowing the size up front would mean calling it twice as often.
TEST(GenexViewsFlatMap, CallsTheFunctionOncePerElement) {
  auto vec = std::vector{1, 2, 3};
  auto calls = 0;
  const auto rng = vec | genex::views::flat_map([&calls](const int n) {
    ++calls;
    return copies(n);
  });
  EXPECT_EQ(calls, 0);
  EXPECT_EQ((rng | genex::to<std::vector>()).size(), 6);
  EXPECT_EQ(calls, 3);

  calls = 0;
  EXPECT_EQ(walk(rng).size(), 6);
  EXPECT_EQ(calls, 3);
}

TEST(GenexViewsFlatMap, InAPipeline) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec
    | genex::views::filter([](const int x) { return x % 2 == 0; })
    | genex::views::flat_map(copies)
    | genex::views::transform([](const int x) { return x + 1; })
    | genex::views::take(4)
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (std::vector{3, 3, 5, 5}));
}

TEST(GenexViewsFlatMap, RvalueOutlivesTheStatement) {
  auto rng = std::vector{1, 2} | genex::views::flat_map(copies);
  EXPECT_EQ(walk(rng), (std::vector{1, 2, 2}));
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1, 2, 2}));
}

TEST(GenexViewsFlatMap, FunctionHasToReturnARange) {
  using fn_t = decltype(genex::views::flat_map);
  constexpr auto twice = [](const int x) { return x * 2; };
  static_assert(std::is_invocable_v<fn_t, std::vector<int>&, decltype(copies)>);
  static_assert(not std::is_invocable_v<fn_t, std::vector<int>&, decltype(twice)>);
}

static_assert([] {
  const auto arr = std::array{1, 2, 3};
  const auto rng = arr | genex::views::flat_map([](const int x) { return std::array{x, x * 10}; });
  return (rng | genex::to<std::vector>()) == std::vector{1, 10, 2, 20, 3, 30};
}());
