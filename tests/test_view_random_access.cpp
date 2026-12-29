#include <gtest/gtest.h>
#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <iterator>
#include <limits>
#include <list>
#include <numeric>
#include <utility>
#include <vector>

import genex.to_container;
import genex.views.chunk;
import genex.views.drop;
import genex.views.drop_last;
import genex.views.iota;
import genex.views.reverse;
import genex.views.slide;
import genex.views.stride;
import genex.views.take;
import genex.views.take_last;
import genex.views.transform;

namespace {
  using vec_t = std::vector<int>;
  using list_t = std::list<int>;

  using strided_t = decltype(genex::views::stride(std::declval<vec_t&>(), 2).begin());
  using chunked_t = decltype(genex::views::chunk(std::declval<vec_t&>(), 2).begin());
  using slid_t = decltype(genex::views::slide(std::declval<vec_t&>(), 2).begin());
  using strided_list_t = decltype(genex::views::stride(std::declval<list_t&>(), 2).begin());
  using chunked_list_t = decltype(genex::views::chunk(std::declval<list_t&>(), 2).begin());
  using slid_list_t = decltype(genex::views::slide(std::declval<list_t&>(), 2).begin());

  constexpr auto twice = [](const int x) { return x * 2; };

  constexpr auto flat = [](const auto &elem) {
    if constexpr (requires { elem.begin(); }) { return vec_t(elem.begin(), elem.end()); }
    else { return elem; }
  };

  // Compares every position, and every pair of them, against what's expected at each index.
  template <typename Rng, typename Exp>
  auto expect_random_access(Rng &&rng, const Exp &exp) -> void {
    const auto first = rng.begin();
    const auto last = rng.end();
    const auto size = static_cast<std::ptrdiff_t>(exp.size());
    static_assert(std::same_as<decltype(rng.begin()), decltype(rng.end())>);
    ASSERT_EQ(last - first, size);
    ASSERT_EQ(static_cast<std::ptrdiff_t>(rng.size()), size);

    for (auto i = std::ptrdiff_t{0}; i <= size; ++i) {
      EXPECT_EQ(first + i, last - (size - i));
      if (i < size) {
        EXPECT_EQ(flat(first[i]), exp[static_cast<std::size_t>(i)]);
        EXPECT_EQ(flat(*(last - (size - i))), exp[static_cast<std::size_t>(i)]);
      }
      for (auto j = std::ptrdiff_t{0}; j <= size; ++j) {
        EXPECT_EQ((first + j) - (first + i), j - i);
        EXPECT_EQ(first + i < first + j, i < j);
        EXPECT_EQ(first + i == first + j, i == j);
      }
    }

    auto forwards = Exp();
    for (auto it = first; it != last; ++it) { forwards.push_back(flat(*it)); }
    EXPECT_EQ(forwards, exp);
    auto backwards = Exp();
    for (auto it = last; it != first;) { backwards.push_back(flat(*--it)); }
    EXPECT_EQ(backwards, Exp(exp.rbegin(), exp.rend()));
  }

  template <typename Rng>
  auto expect_steps_over(Rng &&rng) -> void {
    const auto all = vec_t(rng.begin(), rng.end());
    const auto size = all.size();
    for (auto n = 1uz; n <= size + 2; ++n) {
      auto strided = vec_t();
      auto chunked = std::vector<vec_t>();
      auto slid = std::vector<vec_t>();
      for (auto i = 0uz; i < size; i += n) {
        strided.push_back(all[i]);
        chunked.emplace_back(all.data() + i, all.data() + std::min(i + n, size));
      }
      for (auto i = 0uz; i + n <= size; ++i) { slid.emplace_back(all.data() + i, all.data() + i + n); }

      expect_random_access(rng | genex::views::stride(n), strided);
      expect_random_access(rng | genex::views::chunk(static_cast<int>(n)), chunked);
      expect_random_access(rng | genex::views::slide(n), slid);
    }
  }
}

static_assert(std::random_access_iterator<strided_t>);
static_assert(std::random_access_iterator<chunked_t>);
static_assert(std::random_access_iterator<slid_t>);

// Without random access underneath, there's still no way to jump about.
static_assert(std::forward_iterator<strided_list_t> and not std::bidirectional_iterator<strided_list_t>);
static_assert(std::forward_iterator<chunked_list_t> and not std::bidirectional_iterator<chunked_list_t>);
static_assert(std::forward_iterator<slid_list_t> and not std::bidirectional_iterator<slid_list_t>);

TEST(GenexViewsRandomAccess, StepsOverEverySize) {
  for (auto size = 0; size < 9; ++size) {
    auto vec = vec_t(static_cast<std::size_t>(size));
    std::iota(vec.begin(), vec.end(), 0);
    auto deq = std::deque<int>(vec.begin(), vec.end());
    expect_steps_over(vec);
    expect_steps_over(deq);
    expect_steps_over(genex::views::transform(vec, twice));
    expect_steps_over(genex::views::iota(0, size));
  }
}

TEST(GenexViewsRandomAccess, ComposesFromTheBack) {
  auto vec = vec_t{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  using namespace genex::views;
  EXPECT_EQ(vec | stride(4) | reverse | genex::to<std::vector>(), (vec_t{8, 4, 0}));
  EXPECT_EQ(vec | stride(3) | take_last(2) | genex::to<std::vector>(), (vec_t{6, 9}));
  EXPECT_EQ(vec | stride(4) | drop_last(1) | genex::to<std::vector>(), (vec_t{0, 4}));
  EXPECT_EQ(vec | stride(4) | drop(1) | genex::to<std::vector>(), (vec_t{4, 8}));
  EXPECT_EQ(vec | stride(3) | take(2) | genex::to<std::vector>(), (vec_t{0, 3}));
  EXPECT_EQ(vec | stride(2) | stride(2) | genex::to<std::vector>(), (vec_t{0, 4, 8}));

  const auto chunks = vec | chunk(4) | reverse | transform(flat) | genex::to<std::vector>();
  EXPECT_EQ(chunks, (std::vector<vec_t>{{8, 9}, {4, 5, 6, 7}, {0, 1, 2, 3}}));
  const auto windows = vec | slide(8) | reverse | transform(flat) | genex::to<std::vector>();
  EXPECT_EQ(windows, (std::vector<vec_t>{
    {2, 3, 4, 5, 6, 7, 8, 9}, {1, 2, 3, 4, 5, 6, 7, 8}, {0, 1, 2, 3, 4, 5, 6, 7}}));
}

TEST(GenexViewsRandomAccess, SortsEveryOtherElement) {
  auto vec = vec_t{9, 0, 7, 0, 5, 0, 3, 0, 1};
  auto rng = genex::views::stride(vec, 2);
  std::sort(rng.begin(), rng.end());
  EXPECT_EQ(vec, (vec_t{1, 0, 3, 0, 5, 0, 7, 0, 9}));
}

// A step far wider than the range shouldn't overflow, or turn negative.
TEST(GenexViewsRandomAccess, HugeSteps) {
  auto vec = vec_t{1, 2, 3};
  auto none = vec_t{};
  const auto check = [&](const auto n) {
    expect_random_access(vec | genex::views::stride(n), vec_t{1});
    expect_random_access(vec | genex::views::chunk(n), std::vector<vec_t>{{1, 2, 3}});
    expect_random_access(vec | genex::views::slide(n), std::vector<vec_t>{});
    expect_random_access(none | genex::views::stride(n), vec_t{});
    expect_random_access(none | genex::views::chunk(n), std::vector<vec_t>{});
    EXPECT_EQ(vec | genex::views::stride(n) | genex::to<std::vector>(), vec_t{1});
    EXPECT_EQ((vec | genex::views::chunk(n) | genex::to<std::vector>()).size(), 1uz);
  };
  check(std::numeric_limits<int>::max());
  check(std::numeric_limits<std::int64_t>::max());
  check(std::numeric_limits<std::size_t>::max());
}
