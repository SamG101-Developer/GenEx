#include <gtest/gtest.h>
#include <array>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

import genex.to_container;
import genex.views.filter_map;
import genex.views.iota;
import genex.views.take;
import genex.views.transform;

namespace {
  constexpr auto even_halved = [](const int x) { return x % 2 == 0 ? std::optional(x / 2) : std::nullopt; };

  struct user {
    int id;
    std::optional<std::string> email;
  };

  template <typename Rng>
  auto walk(Rng &&rng) {
    auto out = std::vector<std::remove_cvref_t<decltype(*rng.begin())>>();
    for (const auto &x : rng) { out.push_back(x); }
    return out;
  }
}

TEST(GenexViewsFilterMap, KeepsTheValuesThatExist) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto rng = vec | genex::views::filter_map(even_halved);
  EXPECT_EQ(walk(rng), (std::vector{1, 2, 3}));
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1, 2, 3}));
  EXPECT_EQ(rng | genex::to<std::set>(), (std::set{1, 2, 3}));
}

// A value that converts to false is still a value.
TEST(GenexViewsFilterMap, FalseLikeValuesAreKept) {
  auto vec = std::vector{0, 1, 2};
  EXPECT_EQ(walk(vec | genex::views::filter_map(even_halved)), (std::vector{0, 1}));
  EXPECT_EQ(vec | genex::views::filter_map(even_halved) | genex::to<std::vector>(), (std::vector{0, 1}));
}

TEST(GenexViewsFilterMap, NoneAllAndEmpty) {
  auto odd = std::vector{1, 3};
  auto even = std::vector{2, 4};
  auto none = std::vector<int>{};
  EXPECT_TRUE(walk(odd | genex::views::filter_map(even_halved)).empty());
  EXPECT_TRUE(walk(none | genex::views::filter_map(even_halved)).empty());
  EXPECT_EQ(walk(even | genex::views::filter_map(even_halved)), (std::vector{1, 2}));
  EXPECT_TRUE((odd | genex::views::filter_map(even_halved) | genex::to<std::vector>()).empty());
}

TEST(GenexViewsFilterMap, CanChangeTheType) {
  auto words = std::vector<std::string>{"1", "x", "22"};
  const auto parse = [](const std::string &s) { return s == "x" ? std::nullopt : std::optional(std::stoi(s)); };
  EXPECT_EQ(words | genex::views::filter_map(parse) | genex::to<std::vector>(), (std::vector{1, 22}));
}

// Each value also has to be left where it is, and not moved out of the range.
TEST(GenexViewsFilterMap, MemberPointer) {
  auto users = std::vector<user>{{1, "a@example.com"}, {2, std::nullopt}, {3, "c@example.com"}};
  const auto exp = std::vector<std::string>{"a@example.com", "c@example.com"};
  EXPECT_EQ(walk(users | genex::views::filter_map(&user::email)), exp);
  EXPECT_EQ(users | genex::views::filter_map(&user::email) | genex::to<std::vector>(), exp);
  EXPECT_EQ(users[0].email, "a@example.com");
}

TEST(GenexViewsFilterMap, Projection) {
  auto users = std::vector<user>{{1, {}}, {2, {}}, {4, {}}};
  const auto exp = std::vector{1, 2};
  EXPECT_EQ(users | genex::views::filter_map(even_halved, &user::id) | genex::to<std::vector>(), exp);
  EXPECT_EQ(genex::views::filter_map(users, even_halved, &user::id) | genex::to<std::vector>(), exp);
}

TEST(GenexViewsFilterMap, FromIterators) {
  auto vec = std::vector{1, 2, 4};
  EXPECT_EQ(
    genex::views::filter_map(vec.begin(), vec.end(), even_halved) | genex::to<std::vector>(), (std::vector{1, 2}));
}

TEST(GenexViewsFilterMap, PointersReferToTheOriginal) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec | genex::views::filter_map([](int &x) { return x % 2 == 0 ? &x : nullptr; });
  static_assert(std::is_same_v<decltype(*rng.begin()), int&>);
  for (auto &x : rng) { x = 0; }
  EXPECT_EQ(vec, (std::vector{1, 0, 3, 0}));
}

TEST(GenexViewsFilterMap, CallsTheFunctionOncePerElement) {
  auto vec = std::vector{1, 2, 3, 4};
  auto calls = 0;
  const auto rng = vec | genex::views::filter_map([&calls](const int x) {
    ++calls;
    return even_halved(x);
  });
  EXPECT_EQ(calls, 0);
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1, 2}));
  EXPECT_EQ(calls, 4);

  calls = 0;
  EXPECT_EQ(walk(rng), (std::vector{1, 2}));
  EXPECT_EQ(calls, 4);
}

TEST(GenexViewsFilterMap, CollectsMoveOnlyValues) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec
    | genex::views::filter_map([](const int x) {
      return x == 2 ? std::nullopt : std::optional(std::make_unique<int>(x));
    })
    | genex::to<std::vector>();
  ASSERT_EQ(rng.size(), 2);
  EXPECT_EQ(*rng[0], 1);
  EXPECT_EQ(*rng[1], 3);
}

// Moving to the next element has to replace these references, and not assign through them.
TEST(GenexViewsFilterMap, TuplesOfReferencesAreNotWrittenThrough) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec | genex::views::filter_map([](int &x) { return std::optional(std::tuple<int&>(x)); });
  auto seen = std::vector<int>();
  for (const auto &x : rng) { seen.push_back(std::get<0>(x)); }
  EXPECT_EQ(seen, (std::vector{1, 2, 3}));
  EXPECT_EQ(vec, (std::vector{1, 2, 3}));
}

TEST(GenexViewsFilterMap, InAPipeline) {
  const auto rng = genex::views::iota(0, 100)
    | genex::views::filter_map(even_halved)
    | genex::views::transform([](const int x) { return x * 10; })
    | genex::views::take(3)
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (std::vector{0, 10, 20}));
}

TEST(GenexViewsFilterMap, RvalueOutlivesTheStatement) {
  auto rng = std::vector{1, 2, 4} | genex::views::filter_map(even_halved);
  EXPECT_EQ(walk(rng), (std::vector{1, 2}));
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1, 2}));
}

TEST(GenexViewsFilterMap, FunctionHasToReturnAnOptional) {
  using fn_t = decltype(genex::views::filter_map);
  constexpr auto twice = [](const int x) { return x * 2; };
  constexpr auto is_even = [](const int x) { return x % 2 == 0; };
  static_assert(std::is_invocable_v<fn_t, std::vector<int>&, decltype(even_halved)>);
  static_assert(not std::is_invocable_v<fn_t, std::vector<int>&, decltype(twice)>);
  static_assert(not std::is_invocable_v<fn_t, std::vector<int>&, decltype(is_even)>);
}

static_assert([] {
  const auto arr = std::array{1, 2, 3, 4};
  auto total = 0;
  for (const auto x : arr | genex::views::filter_map(even_halved)) { total += x; }
  return total == 3 and (arr | genex::views::filter_map(even_halved) | genex::to<std::vector>()).size() == 2;
}());
