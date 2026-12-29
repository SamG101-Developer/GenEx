#include <gtest/gtest.h>
#include <algorithm>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <limits>
#include <list>
#include <numeric>
#include <vector>

import genex.to_container;
import genex.views.reverse;
import genex.views.slice;
import genex.views.transform;

TEST(GenexViewsSlice, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::slice(1, 6)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5};
  EXPECT_EQ(rng, exp);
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

TEST(GenexViewsSlice, EveryKindOfRange) {
  for (auto size = 0; size < 6; ++size) {
    auto vec = std::vector<int>(static_cast<std::size_t>(size));
    std::iota(vec.begin(), vec.end(), 0);
    auto deq = std::deque<int>(vec.begin(), vec.end());
    auto lst = std::list<int>(vec.begin(), vec.end());
    auto fwd = std::forward_list<int>(vec.begin(), vec.end());

    for (auto n = 0; n < 8; ++n) {
      for (auto m = 0; m < 8; ++m) {
        const auto lo = std::min(n, size);
        const auto exp = std::vector<int>(vec.begin() + lo, vec.begin() + std::max(lo, std::min(m, size)));
        expect_elements(vec | genex::views::slice(n, m), exp);
        expect_elements(deq | genex::views::slice(n, m), exp);
        expect_elements(lst | genex::views::slice(n, m), exp);
        expect_elements(fwd | genex::views::slice(n, m), exp);
        expect_elements(genex::views::slice(deq.begin(), deq.end(), n, m), exp);
        expect_elements(genex::views::slice(lst.begin(), lst.end(), n, m), exp);
        EXPECT_EQ((lst | genex::views::slice(n, m)).size(), exp.size());

        auto rng = vec | genex::views::transform(twice) | genex::views::slice(n, m);
        expect_elements(rng, doubled(exp));
        expect_elements(rng | genex::views::reverse, reversed(doubled(exp)));
      }
    }

    constexpr auto huge = std::numeric_limits<std::size_t>::max();
    const auto rest = std::vector<int>(vec.begin() + std::min(1, size), vec.end());
    expect_elements(vec | genex::views::slice(1uz, huge), rest);
    expect_elements(deq | genex::views::slice(1uz, huge), rest);
    expect_elements(lst | genex::views::slice(1uz, huge), rest);
  }
}
