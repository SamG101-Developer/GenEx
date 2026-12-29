#include <gtest/gtest.h>
#include <concepts>
#include <string>
#include <utility>
#include <vector>

import genex.to_container;
import genex.views.scan;

TEST(GenexViewsPartialSum, VecInput) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec
    | genex::views::partial_sum
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 3, 6, 10};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsPartialSum, CustomOperation) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec
    | genex::views::partial_sum(std::multiplies{})
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 6, 24};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsPartialSum, EmptyInput) {
  auto vec = std::vector<int>{};
  const auto rng = vec
    | genex::views::partial_sum
    | genex::to<std::vector>();
  EXPECT_TRUE(rng.empty());
}

TEST(GenexViewsScan, SeededScan) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec
    | genex::views::scan(100)
    | genex::to<std::vector>();
  const auto exp = std::vector{101, 103, 106};
  EXPECT_EQ(rng, exp);
}

namespace {
  struct counted {
    static inline auto copies = 0;
    int value = 0;

    counted() = default;
    counted(const int v) : value(v) {}
    counted(const counted &that) : value(that.value) { ++copies; }
    counted(counted &&) = default;
    auto operator=(const counted &that) -> counted& { value = that.value; ++copies; return *this; }
    auto operator=(counted &&) -> counted& = default;
  };
}

TEST(GenexViewsScan, DoesNotCopyTheAccumulator) {
  auto vec = std::vector{1, 2, 3, 4};
  auto rng = vec | genex::views::scan(counted(0), [](counted acc, const int x) {
    acc.value += x;
    return acc;
  });
  auto it = rng.begin();
  counted::copies = 0;
  auto seen = std::vector<int>();
  for (; it != rng.end(); ++it) { seen.push_back((*it).value); }
  EXPECT_EQ(seen, (std::vector{1, 3, 6, 10}));
  EXPECT_EQ(counted::copies, 0);
}

TEST(GenexViewsScan, StringAccumulator) {
  auto vec = std::vector<std::string>{"a", "b", "c"};
  const auto exp = std::vector<std::string>{"a", "ab", "abc"};
  EXPECT_EQ(vec | genex::views::partial_sum | genex::to<std::vector>(), exp);
  EXPECT_EQ(genex::views::scan(vec, std::string()) | genex::to<std::vector>(), exp);
  EXPECT_EQ(vec, (std::vector<std::string>{"a", "b", "c"}));
}

// Each of these hands back a reference to the accumulator, which shouldn't then be moved from into itself.
TEST(GenexViewsScan, OperationReturningTheAccumulator) {
  auto vec = std::vector{1, 2, 3};
  const auto exp = std::vector<std::vector<int>>{{1}, {1, 2}, {1, 2, 3}};
  const auto check = [&](auto op) {
    EXPECT_EQ(genex::views::scan(vec, std::vector<int>(), op) | genex::to<std::vector>(), exp);
  };
  check([](auto &&acc, const int x) -> decltype(auto) {
    acc.push_back(x);
    return std::forward<decltype(acc)>(acc);
  });
  check([](std::vector<int> acc, const int x) {
    acc.push_back(x);
    return acc;
  });
}

// Moving the accumulator is only for operations that accept it.
TEST(GenexViewsScan, OperationTakingAnLvalue) {
  struct seed {};
  struct sum { int value; };
  struct seeded : sum {
    explicit seeded(seed) : sum{0} {}
    seeded(const sum that) : sum(that) {}
  };
  struct add_seeded {
    auto operator()(seed, const int x) const -> seeded { return sum{x}; }
    auto operator()(seeded &acc, const int x) const -> seeded { return sum{acc.value + x}; }
  };
  static_assert(not std::invocable<add_seeded&, seeded, int&>);

  auto vec = std::vector{1, 2, 3};
  auto seen = std::vector<int>();
  for (const auto &acc : genex::views::scan(vec, seed(), add_seeded())) { seen.push_back(acc.value); }
  EXPECT_EQ(seen, (std::vector{1, 3, 6}));
}

// The iterator can be copied, and the copy shouldn't notice the original moving on.
TEST(GenexViewsScan, CopiesAreIndependent) {
  auto vec = std::vector<std::string>{"a", "b", "c"};
  auto rng = genex::views::partial_sum(vec);
  auto it = rng.begin();
  const auto first = it++;
  EXPECT_EQ(*first, "a");
  EXPECT_EQ(*it, "ab");
}
