#include <gtest/gtest.h>
#include <cstddef>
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
