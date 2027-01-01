#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <iterator>
#include <limits>
#include <list>
#include <random>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

import genex.algorithms.adjacent_find;
import genex.algorithms.ends_with;
import genex.algorithms.mismatch;
import genex.algorithms.search;
import genex.algorithms.starts_with;
import genex.concepts;
import genex.views.filter;
import genex.views.take_while;

namespace {
  using namespace std::string_view_literals;

  // Either side of where testing one by one gives way to blocks, and of the blocks' sizes.
  const auto lengths = std::vector<std::size_t>{0, 1, 2, 7, 8, 9, 10, 31, 39, 40, 41, 63, 71, 72, 73, 74, 105, 137, 300};

  struct point {
    int x;
    int y;
  };

  // Every place that two ranges can first differ, including nowhere.
  template <typename Container>
  auto check_mismatch() -> void {
    using value_t = Container::value_type;
    for (const auto count : lengths) {
      for (auto at = 0uz; at <= count; ++at) {
        const auto a = Container(count, value_t{1});
        auto b = a;
        for (auto i = at; i < count; i += 3) { *std::next(b.begin(), static_cast<std::ptrdiff_t>(i)) = value_t{2}; }
        const auto [in1, in2] = genex::mismatch(a, b);
        EXPECT_EQ(static_cast<std::size_t>(std::distance(a.begin(), in1)), at);
        EXPECT_EQ(static_cast<std::size_t>(std::distance(b.cbegin(), typename Container::const_iterator(in2))), at);
      }
    }
  }

  template <typename Container>
  auto check_adjacent_find() -> void {
    using value_t = Container::value_type;
    for (const auto count : lengths) {
      for (auto at = 0uz; at <= count; ++at) {
        auto values = std::vector<value_t>(count);
        for (auto i = 0uz; i < count; ++i) { values[i] = static_cast<value_t>(i % 2); }
        if (at + 1 < count) { values[at + 1] = values[at]; }
        const auto data = Container(values.begin(), values.end());
        EXPECT_EQ(genex::adjacent_find(data), std::adjacent_find(data.begin(), data.end())) << count << ' ' << at;
      }
    }
  }

  // A tiny alphabet, so that there are plenty of partial matches.
  template <typename Text, typename Pattern = Text>
  auto check_search() -> void {
    auto engine = std::mt19937(7);
    for (auto round = 0; round < 3000; ++round) {
      const auto make = [&](const std::size_t count) {
        auto made = std::string(count, 'a');
        for (auto &c : made) { c = static_cast<char>('a' + engine() % 2); }
        return made;
      };
      const auto text_chars = make(engine() % 40);
      const auto pattern_chars = make(engine() % 6);
      const auto text = Text(text_chars.begin(), text_chars.end());
      const auto pattern = Pattern(pattern_chars.begin(), pattern_chars.end());

      const auto exp = std::search(text.begin(), text.end(), pattern.begin(), pattern.end());
      const auto found = genex::search(text, pattern);
      EXPECT_EQ(found.begin(), exp) << text_chars << ' ' << pattern_chars;
      const auto matched = exp == text.end() ? 0 : std::distance(pattern.begin(), pattern.end());
      EXPECT_EQ(std::distance(found.begin(), found.end()), matched);
    }
  }

  template <typename Container>
  auto check_affixes() -> void {
    const auto make = [](const std::string_view chars) { return Container(chars.begin(), chars.end()); };
    const auto text = make("hello world");
    for (const auto affix : {""sv, "h"sv, "hello"sv, "hello world"sv, "hellp"sv, "ello"sv, "hello world!"sv,
                             "d"sv, "world"sv, "xorld"sv, "worl"sv, "!hello world"sv}) {
      EXPECT_EQ(genex::starts_with(text, make(affix)), "hello world"sv.starts_with(affix)) << affix;
      EXPECT_EQ(genex::ends_with(text, make(affix)), "hello world"sv.ends_with(affix)) << affix;
    }
    EXPECT_TRUE(genex::starts_with(make(""), make("")));
    EXPECT_TRUE(genex::ends_with(make(""), make("")));
    EXPECT_FALSE(genex::starts_with(make(""), make("a")));
    EXPECT_FALSE(genex::ends_with(make(""), make("a")));
  }
}

TEST(GenexMismatch, EachPosition) {
  check_mismatch<std::vector<int>>();
  check_mismatch<std::vector<char>>();
  check_mismatch<std::vector<short>>();
  check_mismatch<std::vector<std::int64_t>>();
  check_mismatch<std::vector<double>>();
  check_mismatch<std::deque<int>>();
  check_mismatch<std::forward_list<int>>();
}

TEST(GenexMismatch, DifferentLengths) {
  const auto a = std::vector{1, 2, 3};
  const auto b = std::vector{1, 2, 3, 4};
  const auto lst = std::list{1, 2};
  EXPECT_EQ(genex::mismatch(a, b).in1, a.end());
  EXPECT_EQ(genex::mismatch(a, b).in2, b.begin() + 3);
  EXPECT_EQ(genex::mismatch(b, lst).in1, b.begin() + 2);
  EXPECT_EQ(genex::mismatch(b, lst).in2, lst.end());
}

TEST(GenexMismatch, ComparatorAndProjections) {
  const auto a = std::vector<point>{{1, 0}, {2, 0}, {3, 0}};
  const auto b = std::vector{1, 2, 4};
  EXPECT_EQ(genex::mismatch(a, b, {}, &point::x).in2, b.begin() + 2);
  const auto same_parity = [](const int x, const int y) { return x % 2 == y % 2; };
  EXPECT_EQ(genex::mismatch(b, std::vector{3, 4, 5}, same_parity).in1, b.begin() + 2);
}

// Comparing bytes would get both of these wrong.
TEST(GenexMismatch, FloatsCompareByValue) {
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  const auto a = std::vector{0.0, nan};
  const auto b = std::vector{-0.0, nan};
  EXPECT_EQ(genex::mismatch(a, b).in1, a.begin() + 1);
}

TEST(GenexMismatch, Rvalues) {
  const auto a = std::vector{1, 2};
  using result_t = decltype(genex::mismatch(a, std::vector{1, 3}));
  static_assert(std::is_same_v<decltype(result_t::in1), std::vector<int>::const_iterator>);
  static_assert(std::is_same_v<decltype(result_t::in2), genex::dangling>);
}

TEST(GenexAffixes, EachContainer) {
  check_affixes<std::string>();
  check_affixes<std::vector<char>>();
  check_affixes<std::deque<char>>();
  check_affixes<std::list<char>>();
  check_affixes<std::forward_list<char>>();
}

TEST(GenexAffixes, MixedRanges) {
  const auto text = std::string("hello");
  const auto lst = std::list{'l', 'o'};
  EXPECT_TRUE(genex::ends_with(text, lst));
  EXPECT_TRUE(genex::ends_with(lst, std::string("o")));
  EXPECT_FALSE(genex::ends_with(lst, text));
  EXPECT_TRUE(genex::starts_with(text, std::list{'h', 'e'}));
  EXPECT_TRUE(genex::starts_with(text, "he"sv));
}

TEST(GenexAffixes, SentinelRanges) {
  const auto data = std::vector{1, 2, 3, 4, 5, 6};
  const auto even = data | genex::views::filter([](const int x) { return x % 2 == 0; });
  const auto small = data | genex::views::take_while([](const int x) { return x < 5; });
  EXPECT_TRUE(genex::starts_with(even, std::vector{2, 4}));
  EXPECT_FALSE(genex::starts_with(even, std::vector{2, 3}));
  EXPECT_TRUE(genex::starts_with(small, std::vector{1, 2}));
  EXPECT_FALSE(genex::starts_with(small, data));
}

TEST(GenexAffixes, ComparatorAndProjections) {
  const auto points = std::vector<point>{{1, 9}, {2, 8}, {3, 7}};
  EXPECT_TRUE(genex::starts_with(points, std::vector{1, 2}, {}, &point::x));
  EXPECT_TRUE(genex::ends_with(points, std::vector{8, 7}, {}, &point::y));
  const auto fold = [](const char a, const char b) { return (a | 32) == (b | 32); };
  EXPECT_TRUE(genex::starts_with("HELLO"sv, "he"sv, fold));
  EXPECT_TRUE(genex::ends_with("HELLO"sv, "lo"sv, fold));
}

TEST(GenexSearch, EachContainer) {
  check_search<std::string>();
  check_search<std::vector<int>>();
  check_search<std::vector<short>>();
  check_search<std::deque<char>>();
  check_search<std::list<char>>();
  check_search<std::forward_list<char>>();
  check_search<std::string, std::list<char>>();
  check_search<std::list<char>, std::string>();
}

TEST(GenexSearch, EmptyPatternIsAtTheStart) {
  const auto text = std::string("abc");
  const auto found = genex::search(text, ""sv);
  EXPECT_EQ(found.begin(), text.begin());
  EXPECT_TRUE(found.empty());
}

TEST(GenexSearch, ComparatorAndProjections) {
  const auto points = std::vector<point>{{1, 0}, {2, 0}, {3, 0}, {4, 0}};
  EXPECT_EQ(genex::search(points, std::vector{3, 4}, {}, &point::x).begin(), points.begin() + 2);
  const auto fold = [](const char a, const char b) { return (a | 32) == (b | 32); };
  const auto text = "say HELLO"sv;
  EXPECT_EQ(genex::search(text, "hello"sv, fold).begin(), text.begin() + 4);
}

static_assert(std::is_same_v<
  decltype(genex::search(std::declval<std::string>(), std::declval<std::string_view>())), genex::dangling>);

TEST(GenexAdjacentFind, EachContainer) {
  check_adjacent_find<std::vector<int>>();
  check_adjacent_find<std::vector<char>>();
  check_adjacent_find<std::vector<float>>();
  check_adjacent_find<std::vector<std::int64_t>>();
  check_adjacent_find<std::vector<bool>>();
  check_adjacent_find<std::deque<int>>();
  check_adjacent_find<std::forward_list<int>>();
}

TEST(GenexAdjacentFind, PredicateAndProjection) {
  const auto data = std::vector{1, 3, 5, 4, 6};
  const auto descends = [](const int a, const int b) { return a > b; };
  EXPECT_EQ(genex::adjacent_find(data, descends), data.begin() + 2);
  const auto points = std::vector<point>{{1, 5}, {2, 5}, {2, 6}};
  EXPECT_EQ(genex::adjacent_find(points, {}, &point::x), points.begin() + 1);
  EXPECT_EQ(genex::adjacent_find(points, {}, &point::y), points.begin());
  EXPECT_EQ(genex::adjacent_find(data.begin(), data.end(), descends), data.begin() + 2);
}

static_assert([] {
  constexpr auto data = std::array{1, 2, 2, 3};
  constexpr auto other = std::array{1, 2, 3};
  return genex::mismatch(data, other).in1 == data.begin() + 2
    and genex::adjacent_find(data) == data.begin() + 1
    and genex::search(data, std::array{2, 3}).begin() == data.begin() + 2
    and genex::starts_with(data, std::array{1, 2})
    and genex::ends_with(data, std::array{2, 3})
    and not genex::ends_with(data, std::array{1, 3});
}());
