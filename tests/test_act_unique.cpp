#include <list>
#include <gtest/gtest.h>
#include <algorithm>
#include <functional>
#include <random>
#include <utility>
#include <vector>
#include <set>

import genex.actions.unique;

TEST(GenexActionsUnique, VecInput) {
  auto vec = std::vector{1, 1, 2, 2, 2, 3, 1, 1};
  vec |= genex::actions::unique;
  const auto exp = std::vector{1, 2, 3, 1};
  EXPECT_EQ(vec, exp);
}

TEST(GenexActionsUnique, NoAdjacentDuplicates) {
  auto vec = std::vector{1, 2, 3};
  vec |= genex::actions::unique;
  const auto exp = std::vector{1, 2, 3};
  EXPECT_EQ(vec, exp);
}

TEST(GenexActionsUnique, EmptyInput) {
  auto vec = std::vector<int>{};
  vec |= genex::actions::unique;
  EXPECT_TRUE(vec.empty());
}

TEST(GenexActionsUnique, ListInput) {
  auto list = std::list{1, 1, 2, 3, 3};
  list |= genex::actions::unique;
  const auto exp = std::list{1, 2, 3};
  EXPECT_EQ(list, exp);
}

// A multiset's elements can't be assigned to, so these are erased one at a time.
TEST(GenexActionsUnique, MultisetInput) {
  auto set = std::multiset{1, 1, 2, 3, 3, 3};
  set |= genex::actions::unique;
  EXPECT_EQ(set, (std::multiset{1, 2, 3}));
}

TEST(GenexActionsUnique, MultisetWithAComparison) {
  auto set = std::multiset{1, 2, 3, 4, 8};
  set |= genex::actions::unique([](const int a, const int b) { return a / 2 == b / 2; });
  EXPECT_EQ(set, (std::multiset{1, 2, 4, 8}));
}

TEST(GenexActionsUnique, EmptyMultiset) {
  auto set = std::multiset<int>{};
  set |= genex::actions::unique;
  EXPECT_TRUE(set.empty());
}

// Which way each stretch is handled depends on how often the data repeats, so these cover both ways, switching between
// them, and the sizes around where a sample and a stretch end.
TEST(GenexActionsUnique, MatchesStdUnique) {
  auto engine = std::mt19937(11);
  for (const auto size : {0, 1, 2, 3, 63, 64, 65, 66, 67, 1086, 1087, 1088, 1089, 1090, 5000}) {
    for (const auto change_one_in : {1, 2, 3, 10, 100, 0}) {
      auto vec = std::vector<int>();
      auto value = 0;
      for (auto i = 0; i < size; ++i) {
        // Zero mixes the two extremes, to switch part way through.
        const auto odds = change_one_in != 0 ? change_one_in : (i / 1500 % 2 == 0 ? 2 : 200);
        if (engine() % static_cast<unsigned>(odds) == 0) { ++value; }
        vec.push_back(value);
      }
      auto exp = vec;
      exp.erase(std::unique(exp.begin(), exp.end()), exp.end());
      vec |= genex::actions::unique;
      EXPECT_EQ(vec, exp) << size << ' ' << change_one_in;
    }
  }
}

// The first of each run is the one that stays, even where the rest only look equal through the projection.
TEST(GenexActionsUnique, KeepsTheFirstOfEachRun) {
  auto engine = std::mt19937(12);
  auto vec = std::vector<std::pair<int, int>>();
  for (auto i = 0; i < 3000; ++i) { vec.emplace_back(static_cast<int>(engine() % 2), i); }
  const auto same_first = [](const auto &a, const auto &b) { return a.first == b.first; };
  auto exp = vec;
  exp.erase(std::unique(exp.begin(), exp.end(), same_first), exp.end());
  auto projected = vec;

  vec |= genex::actions::unique(same_first);
  EXPECT_EQ(vec, exp);
  genex::actions::unique(projected, std::equal_to<>{}, &std::pair<int, int>::first);
  EXPECT_EQ(projected, exp);
}
