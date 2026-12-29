#include <gtest/gtest.h>
#include <algorithm>
#include <cstddef>
#include <deque>
#include <limits>
#include <list>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

import genex.actions.drop_last;
import genex.actions.take_last;

namespace {
  // Cuts at every position, so that lists are walked from both ends.
  template <typename Rng>
  auto expect_cuts_everywhere() -> void {
    for (auto size = 0; size < 8; ++size) {
      auto all = std::vector<int>();
      for (auto i = 0; i < size; ++i) { all.push_back(i); }
      for (auto n = 0; n < 10; ++n) {
        const auto cut = all.end() - std::min(n, size);

        auto dropped = Rng(all.begin(), all.end());
        dropped |= genex::actions::drop_last(n);
        EXPECT_EQ(dropped, Rng(all.begin(), cut));

        auto taken = Rng(all.begin(), all.end());
        taken |= genex::actions::take_last(n);
        EXPECT_EQ(taken, Rng(cut, all.end()));
      }
    }
  }
}

TEST(GenexActionsDropLast, DropsTheLastElements) {
  auto vec = std::vector{1, 2, 3, 4};
  vec |= genex::actions::drop_last(1);
  EXPECT_EQ(vec, (std::vector{1, 2, 3}));
  static_cast<void>(genex::actions::drop_last(vec, 2));
  EXPECT_EQ(vec, (std::vector{1}));
}

TEST(GenexActionsDropLast, OnAnRvalue) {
  const auto list = std::list<std::string>{"a", "b", "c"} | genex::actions::drop_last(2);
  EXPECT_EQ(list, (std::list<std::string>{"a"}));
}

TEST(GenexActionsDropLast, EveryCutOfEveryContainer) {
  expect_cuts_everywhere<std::vector<int>>();
  expect_cuts_everywhere<std::deque<int>>();
  expect_cuts_everywhere<std::list<int>>();
  expect_cuts_everywhere<std::set<int>>();
}

// These can only be walked forwards, in whatever order they come.
TEST(GenexActionsDropLast, ForwardOnlyContainer) {
  const auto all = std::unordered_set{1, 2, 3, 4, 5};

  auto dropped = all;
  const auto dropped_order = std::vector<int>(dropped.begin(), dropped.end());
  dropped |= genex::actions::drop_last(2);
  EXPECT_EQ(dropped, std::unordered_set<int>(dropped_order.begin(), dropped_order.begin() + 3));

  auto taken = all;
  const auto taken_order = std::vector<int>(taken.begin(), taken.end());
  taken |= genex::actions::take_last(2);
  EXPECT_EQ(taken, std::unordered_set<int>(taken_order.end() - 2, taken_order.end()));
}

TEST(GenexActionsDropLast, HugeCount) {
  constexpr auto huge = std::numeric_limits<std::size_t>::max();
  auto list = std::list{1, 2, 3};
  list |= genex::actions::take_last(huge);
  EXPECT_EQ(list.size(), 3uz);
  list |= genex::actions::drop_last(huge);
  EXPECT_TRUE(list.empty());
}
