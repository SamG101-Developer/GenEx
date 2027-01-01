#include <gtest/gtest.h>
#include <cstddef>
#include <limits>
#include <list>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

import genex.actions.concat;
import genex.actions.filter;
import genex.actions.remove;
import genex.actions.remove_if;
import genex.actions.reverse;
import genex.actions.unique;
import genex.to_container;
import genex.views.filter;
import genex.views.remove;
import genex.views.remove_if;

namespace {
  constexpr auto is_even = [](const int x) { return x % 2 == 0; };
}

// These shift elements down rather than erasing one at a time, so order and every position in the input matter.
TEST(GenexActionsCompaction, RemoveIfKeepsOrder) {
  for (const auto &[in, exp] : std::vector<std::pair<std::vector<int>, std::vector<int>>>{
         {{}, {}}, {{2}, {}}, {{1}, {1}}, {{2, 4}, {}}, {{1, 3}, {1, 3}}, {{2, 1, 4, 3}, {1, 3}}, {{1, 2, 3, 4, 5}, {1, 3, 5}}
       }) {
    auto vec = in;
    vec |= genex::actions::remove_if(is_even);
    EXPECT_EQ(vec, exp);
  }
}

TEST(GenexActionsCompaction, PredicateRunsOncePerElement) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  auto calls = 0;
  vec |= genex::actions::remove_if([&calls](const int x) {
    ++calls;
    return x % 2 == 0;
  });
  EXPECT_EQ(calls, 6);
}

namespace {
  // Compares against doing it one at a time, with each element checked once and in order. Plain values are tested in
  // blocks, so these cover sizes either side of one, and blocks that are kept, removed and mixed next to each other.
  template <typename T>
  auto check_remove_if() -> void {
    const auto patterns = std::vector<bool(*)(std::size_t)>{
      [](std::size_t) { return true; },
      [](std::size_t) { return false; },
      [](const std::size_t i) { return i == 0; },
      [](const std::size_t i) { return i % 2 == 0; },
      [](const std::size_t i) { return i % 100 == 50; },
      [](const std::size_t i) { return i % 100 != 50; },
      [](const std::size_t i) { return i / 32 % 2 == 0; },
      [](const std::size_t i) { return i / 32 % 3 == 1 or i == 70; },
      [](const std::size_t i) { return i * 2654435761u % 7 < 3; },
    };
    for (const auto count : {0uz, 1uz, 2uz, 31uz, 32uz, 33uz, 63uz, 64uz, 65uz, 96uz, 200uz, 1500uz}) {
      for (const auto removes : patterns) {
        auto vec = std::vector<T>();
        auto exp = std::vector<T>();
        for (auto i = 0uz; i < count; ++i) {
          vec.push_back(static_cast<T>(i));
          if (not removes(i)) { exp.push_back(static_cast<T>(i)); }
        }
        auto calls = 0uz;
        auto in_order = true;
        vec |= genex::actions::remove_if([&](const T x) {
          in_order = in_order and x == static_cast<T>(calls);
          return removes(calls++);
        });
        EXPECT_EQ(vec, exp) << "with " << count << " elements";
        EXPECT_EQ(calls, count);
        EXPECT_TRUE(in_order);
      }
    }
  }
}

TEST(GenexActionsCompaction, RemoveIfAcrossBlocks) {
  check_remove_if<int>();
  check_remove_if<float>();
  check_remove_if<double>();
  check_remove_if<std::size_t>();
  check_remove_if<short>();
  check_remove_if<unsigned char>();
}

namespace {
  // Runs of each length, so that some end at, before and after the end of a block.
  template <typename T>
  auto check_unique() -> void {
    for (const auto run : {1uz, 2uz, 3uz, 10uz, 31uz, 32uz, 33uz, 100uz, 5000uz}) {
      for (const auto count : {0uz, 1uz, 2uz, 32uz, 33uz, 34uz, 64uz, 65uz, 66uz, 200uz, 1500uz}) {
        auto vec = std::vector<T>();
        auto exp = std::vector<T>();
        for (auto i = 0uz; i < count; ++i) {
          vec.push_back(static_cast<T>(i / run % 100));
          if (i % run == 0) { exp.push_back(vec.back()); }
        }
        vec |= genex::actions::unique;
        EXPECT_EQ(vec, exp) << count << " elements in runs of " << run;
      }
    }
  }

  // The views test blocks too, but collect what's kept in a buffer that's emptied whenever it fills up.
  template <typename T>
  auto check_collecting() -> void {
    for (const auto count : {0uz, 1uz, 31uz, 32uz, 33uz, 255uz, 256uz, 257uz, 288uz, 300uz, 1500uz}) {
      for (const auto every : {1uz, 2uz, 3uz, 50uz, 5000uz}) {
        auto vec = std::vector<T>();
        auto zeros = std::vector<T>();
        auto others = std::vector<T>();
        for (auto i = 0uz; i < count; ++i) {
          vec.push_back(i % every == 0 ? T{0} : static_cast<T>(i % 100 + 1));
          (i % every == 0 ? zeros : others).push_back(vec.back());
        }
        const auto is_zero = [](const T x) { return x == T{0}; };
        EXPECT_EQ(vec | genex::views::filter(is_zero) | genex::to<std::vector>(), zeros);
        EXPECT_EQ(vec | genex::views::remove_if(is_zero) | genex::to<std::vector>(), others);
        EXPECT_EQ(vec | genex::views::remove(T{0}) | genex::to<std::vector>(), others);
      }
    }
  }
}

TEST(GenexActionsCompaction, UniqueAcrossBlocks) {
  check_unique<int>();
  check_unique<float>();
  check_unique<double>();
  check_unique<std::size_t>();
  check_unique<short>();
  check_unique<unsigned char>();
}

TEST(GenexActionsCompaction, UniqueKeepsEveryNan) {
  auto vec = std::vector(100, std::numeric_limits<double>::quiet_NaN());
  vec |= genex::actions::unique;
  EXPECT_EQ(vec.size(), 100uz);
}

// Each is close to the one before, but not to the last one kept, which is what has to be compared to.
TEST(GenexActionsCompaction, UniqueWithAComparisonAcrossBlocks) {
  auto vec = std::vector<int>();
  auto exp = std::vector<int>();
  for (auto i = 0; i < 200; ++i) {
    vec.push_back(i);
    if (i % 3 == 0) { exp.push_back(i); }
  }
  vec |= genex::actions::unique([](const int a, const int b) { return b - a < 3; });
  EXPECT_EQ(vec, exp);
}

TEST(GenexActionsCompaction, CollectingViewsAcrossBlocks) {
  check_collecting<int>();
  check_collecting<float>();
  check_collecting<double>();
  check_collecting<std::size_t>();
  check_collecting<short>();
  check_collecting<unsigned char>();
}

static_assert([] {
  auto vec = std::vector<int>(100, 1);
  vec[40] = 2;
  vec |= genex::actions::unique;
  return vec.size();
}() == 3);

static_assert([] {
  const auto vec = std::vector<int>(100, 1);
  return (vec | genex::views::filter([](const int x) { return x == 1; }) | genex::to<std::vector>()).size();
}() == 100);

TEST(GenexActionsCompaction, RemovePointers) {
  auto values = std::vector<int>(100);
  auto pointers = std::vector<int*>();
  for (auto i = 0uz; i < values.size(); ++i) { pointers.push_back(i % 3 == 0 ? nullptr : &values[i]); }
  pointers |= genex::actions::remove_if([](const int *const p) { return p == nullptr; });
  ASSERT_EQ(pointers.size(), 66uz);
  EXPECT_EQ(pointers.front(), &values[1]);
  EXPECT_EQ(pointers.back(), &values[98]);
}

static_assert([] {
  auto vec = std::vector<int>(100, 1);
  vec[40] = 2;
  vec |= genex::actions::remove_if([](const int x) { return x == 2; });
  return vec.size();
}() == 99);

TEST(GenexActionsCompaction, RemoveAndFilter) {
  auto removed = std::vector{1, 2, 1, 3, 1};
  removed |= genex::actions::remove(1);
  EXPECT_EQ(removed, (std::vector{2, 3}));

  auto filtered = std::vector{1, 2, 3, 4};
  filtered |= genex::actions::filter(is_even);
  EXPECT_EQ(filtered, (std::vector{2, 4}));
}

TEST(GenexActionsCompaction, MoveOnlyElements) {
  auto vec = std::vector<std::unique_ptr<int>>{};
  for (auto i = 0; i < 5; ++i) { vec.push_back(std::make_unique<int>(i)); }
  vec |= genex::actions::remove_if([](const std::unique_ptr<int> &p) { return *p % 2 == 0; });

  ASSERT_EQ(vec.size(), 2uz);
  EXPECT_EQ(*vec[0], 1);
  EXPECT_EQ(*vec[1], 3);
}

TEST(GenexActionsCompaction, OverAList) {
  auto lst = std::list{1, 2, 3, 4};
  lst |= genex::actions::remove_if(is_even);
  EXPECT_EQ(lst, (std::list{1, 3}));
}

TEST(GenexActionsCompaction, ElementsThatCantBeAssigned) {
  auto set = std::set{1, 2, 3, 4};
  set |= genex::actions::filter(is_even);
  EXPECT_EQ(set, (std::set{2, 4}));
}

TEST(GenexActionsCompaction, Unique) {
  for (const auto &[in, exp] : std::vector<std::pair<std::vector<int>, std::vector<int>>>{
         {{}, {}}, {{1}, {1}}, {{1, 1}, {1}}, {{1, 2}, {1, 2}}, {{1, 1, 2, 2, 1, 1}, {1, 2, 1}}, {{1, 2, 2, 3}, {1, 2, 3}}
       }) {
    auto vec = in;
    vec |= genex::actions::unique;
    EXPECT_EQ(vec, exp);
  }
}

TEST(GenexActionsCompaction, ReverseOddAndEven) {
  for (const auto &[in, exp] : std::vector<std::pair<std::vector<int>, std::vector<int>>>{
         {{}, {}}, {{1}, {1}}, {{1, 2}, {2, 1}}, {{1, 2, 3}, {3, 2, 1}}, {{1, 2, 3, 4}, {4, 3, 2, 1}}
       }) {
    auto vec = in;
    vec |= genex::actions::reverse;
    EXPECT_EQ(vec, exp);
  }
}

TEST(GenexActionsCompaction, ConcatCopiesAnLvalueAndLeavesItIntact) {
  auto lhs = std::vector<std::string>{"a"};
  const auto rhs = std::vector<std::string>{"b", "c"};
  lhs |= genex::actions::concat(rhs);
  EXPECT_EQ(lhs, (std::vector<std::string>{"a", "b", "c"}));
  EXPECT_EQ(rhs.size(), 2uz);
}

TEST(GenexActionsCompaction, ConcatMovesFromAnRvalue) {
  auto lhs = std::vector<std::unique_ptr<int>>{};
  auto rhs = std::vector<std::unique_ptr<int>>{};
  rhs.push_back(std::make_unique<int>(1));
  lhs |= genex::actions::concat(std::move(rhs));

  ASSERT_EQ(lhs.size(), 1uz);
  EXPECT_EQ(*lhs[0], 1);
}

TEST(GenexActionsCompaction, ConcatDifferentContainers) {
  auto lhs = std::vector{1};
  auto rhs = std::list{2, 3};
  lhs |= genex::actions::concat(rhs);
  EXPECT_EQ(lhs, (std::vector{1, 2, 3}));
}
