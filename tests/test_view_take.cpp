#include <gtest/gtest.h>
#include <cstddef>
#include <limits>
#include <numeric>
#include <algorithm>
#include <deque>
#include <forward_list>
#include <list>
#include <vector>

import genex.concepts;
import genex.to_container;
import genex.views.reverse;
import genex.views.take;
import genex.views.take_last;
import genex.views.take_while;
import genex.views.transform;

TEST(GenexViewsTake, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take(4)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeLast, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take_last(4)
    | genex::to<std::vector>();
  const auto exp = std::vector{6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeWhile, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::take_while([](auto x) { return x < 5; })
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsTakeLast, EveryIteratorStrength) {
  const auto vec = std::vector{1, 2, 3, 4, 5};
  auto deq = std::deque<int>(vec.begin(), vec.end());
  auto lst = std::list<int>(vec.begin(), vec.end());
  auto fwd = std::forward_list<int>(vec.begin(), vec.end());

  for (auto n = 0; n < 8; ++n) {
    const auto exp = std::vector<int>(vec.end() - std::min(n, 5), vec.end());
    EXPECT_EQ(deq | genex::views::take_last(n) | genex::to<std::vector>(), exp);
    EXPECT_EQ(lst | genex::views::take_last(n) | genex::to<std::vector>(), exp);
    EXPECT_EQ(fwd | genex::views::take_last(n) | genex::to<std::vector>(), exp);
  }
}

namespace {
  constexpr auto twice = [](const int x) { return x * 2; };

  // Checks both what iterating gives, and what a container is filled with.
  template <typename Rng>
  auto expect_elements(Rng &&rng, const std::vector<int> &exp) -> void {
    auto walked = std::vector<int>();
    for (const auto x : rng) { walked.push_back(x); }
    EXPECT_EQ(walked, exp);
    EXPECT_EQ(rng | genex::to<std::vector>(), exp);
  }

  auto doubled(std::vector<int> vec) -> std::vector<int> {
    for (auto &x : vec) { x *= 2; }
    return vec;
  }

  auto reversed(std::vector<int> vec) -> std::vector<int> {
    std::reverse(vec.begin(), vec.end());
    return vec;
  }
}

TEST(GenexViewsTake, EveryKindOfRange) {
  for (auto size = 0; size < 6; ++size) {
    auto vec = std::vector<int>(static_cast<std::size_t>(size));
    std::iota(vec.begin(), vec.end(), 0);
    auto deq = std::deque<int>(vec.begin(), vec.end());
    auto lst = std::list<int>(vec.begin(), vec.end());
    auto fwd = std::forward_list<int>(vec.begin(), vec.end());

    for (auto n = 0; n < 8; ++n) {
      const auto exp = std::vector<int>(vec.begin(), vec.begin() + std::min(n, size));
      expect_elements(vec | genex::views::take(n), exp);
      expect_elements(deq | genex::views::take(n), exp);
      expect_elements(lst | genex::views::take(n), exp);
      expect_elements(fwd | genex::views::take(n), exp);
      expect_elements(genex::views::take(deq.begin(), deq.end(), n), exp);
      expect_elements(genex::views::take(lst.begin(), lst.end(), n), exp);
      EXPECT_EQ((deq | genex::views::take(n)).size(), exp.size());
      EXPECT_EQ((lst | genex::views::take(n)).size(), exp.size());

      auto rng = vec | genex::views::transform(twice) | genex::views::take(n);
      expect_elements(rng, doubled(exp));
      expect_elements(rng | genex::views::reverse, reversed(doubled(exp)));
    }

    // A count that's huge or negative takes everything or nothing.
    constexpr auto huge = std::numeric_limits<std::size_t>::max();
    expect_elements(vec | genex::views::take(huge), vec);
    expect_elements(deq | genex::views::take(huge), vec);
    expect_elements(lst | genex::views::take(huge), vec);
    expect_elements(vec | genex::views::take(-1), {});
    expect_elements(deq | genex::views::take(-1), {});
    expect_elements(lst | genex::views::take(-1), {});
  }
}

// A view over a list has a size, but only by walking all of it, which taking a few elements shouldn't do.
TEST(GenexViewsTake, DoesNotWalkAViewForItsSize) {
  auto lst = std::list<int>(1000, 1);
  auto calls = 0;
  auto rng = lst
    | genex::views::transform([&calls](const int x) { ++calls; return x; })
    | genex::views::take(3);
  static_assert(not genex::has_member_size<decltype(rng)>);
  EXPECT_EQ((rng | genex::to<std::vector>()).size(), 3uz);
  EXPECT_EQ(calls, 3);
}
