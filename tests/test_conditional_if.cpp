#include <gtest/gtest.h>
#include <iostream>
#include <type_traits>
#include <vector>

import genex.conditional.if_;
import genex.views.transform;
import genex.to_container;

TEST(GenexConditionalIf, BasicIf) {
  auto x = 0;
  auto printer = [&x]() mutable {
    x = 1;
    std::cout << "Condition met!" << std::endl;
  };

  const auto vec1 = std::vector{1, 2, 3, 4, 5};
  const auto vec2 = vec1
    | genex::views::transform([](const auto x) { return x * 2; })
    | genex::to<std::vector>()
    | genex::if_not(&std::vector<int>::empty, printer);

  const auto exp = std::vector{2, 4, 6, 8, 10};
  EXPECT_EQ(vec2, exp);
  EXPECT_EQ(x, 1);
}

TEST(GenexConditionalIf, IfEmpty) {
  auto calls = 0;
  const auto count = [&calls] { ++calls; };
  auto none = std::vector<int>{};
  auto some = std::vector{1};

  EXPECT_EQ(none | genex::if_empty(count), none);
  EXPECT_EQ(calls, 1);
  EXPECT_EQ(some | genex::if_empty(count), some);
  EXPECT_EQ(calls, 1);
}

TEST(GenexConditionalIf, IfNotEmpty) {
  auto calls = 0;
  const auto count = [&calls] { ++calls; };
  auto none = std::vector<int>{};
  auto some = std::vector{1};

  EXPECT_EQ(none | genex::if_not_empty(count), none);
  EXPECT_EQ(calls, 0);
  EXPECT_EQ(some | genex::if_not_empty(count), some);
  EXPECT_EQ(calls, 1);
}

namespace {
  constexpr auto nothing = [] {};
}

static_assert(std::is_invocable_v<decltype(genex::if_empty), std::vector<int>&, decltype(nothing)>);
static_assert(not std::is_invocable_v<decltype(genex::if_empty), int, decltype(nothing)>);
static_assert(not std::is_invocable_v<decltype(genex::if_not_empty), std::vector<int>&, int>);
