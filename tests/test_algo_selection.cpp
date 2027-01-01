#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <type_traits>
#include <vector>

import genex.algorithms.equal_range;
import genex.algorithms.is_sorted;
import genex.algorithms.max_element;
import genex.algorithms.min_element;
import genex.algorithms.minmax_element;
import genex.algorithms.nth_element;
import genex.algorithms.partial_sort;
import genex.concepts;
import genex.views.transform;

namespace {
  struct keyed {
    int key;
    int payload;
  };

  // Random, few unique, sorted, backwards, all equal, an organ pipe, and sorted but for a few.
  constexpr auto patterns = 7;

  auto make_ints(const int pattern, const std::size_t count) -> std::vector<int> {
    auto engine = std::mt19937(static_cast<unsigned>(count) * 31 + static_cast<unsigned>(pattern));
    auto data = std::vector<int>(count);
    const auto n = static_cast<int>(count);
    for (auto i = 0; i < n; ++i) {
      data[static_cast<std::size_t>(i)] =
        pattern == 0 ? static_cast<int>(engine())
        : pattern == 1 ? static_cast<int>(engine() % 4)
        : pattern == 3 ? n - i
        : pattern == 4 ? 7
        : pattern == 5 ? std::min(i, n - i)
        : i;
    }
    if (pattern == 6 and count > 1) {
      for (auto i = 0uz; i < count / 50 + 1; ++i) { std::swap(data[engine() % count], data[engine() % count]); }
    }
    return data;
  }

  const auto lengths = std::vector<std::size_t>{0, 1, 2, 3, 8, 23, 24, 25, 32, 33, 65, 128, 129, 130, 400, 5000};

  // Each end, either side of where partial_sort changes how it works, and some in the middle.
  auto positions(const std::size_t count) -> std::vector<std::size_t> {
    auto all = std::vector<std::size_t>{0, 1, 2, count / 64, count / 64 + 1, count / 10, count / 2, count * 9 / 10, count};
    if (count > 0) { all.push_back(count - 1); }
    std::erase_if(all, [&](const std::size_t at) { return at > count; });
    return all;
  }

  template <typename T, typename Less = std::less<>>
  auto check_selection(const std::vector<int> &ints, auto make, Less less = {}) -> void {
    auto input = std::vector<T>();
    for (const auto x : ints) { input.push_back(make(x)); }
    auto sorted = input;
    std::sort(sorted.begin(), sorted.end(), less);

    for (const auto at : positions(input.size())) {
      const auto offset = static_cast<std::ptrdiff_t>(at);
      auto nth = input;
      EXPECT_EQ(genex::nth_element(nth, nth.begin() + offset, less), nth.end());
      if (at < nth.size()) { EXPECT_EQ(nth[at], sorted[at]); }
      for (auto i = 0uz; i < nth.size(); ++i) {
        if (i < at and at < nth.size()) { EXPECT_FALSE(less(nth[at], nth[i])); }
        if (i > at) { EXPECT_FALSE(less(nth[i], nth[at])); }
      }
      std::sort(nth.begin(), nth.end(), less);
      EXPECT_EQ(nth, sorted);

      auto partial = input;
      EXPECT_EQ(genex::partial_sort(partial, partial.begin() + offset, less), partial.end());
      EXPECT_TRUE(std::equal(partial.begin(), partial.begin() + offset, sorted.begin()));
      std::sort(partial.begin(), partial.end(), less);
      EXPECT_EQ(partial, sorted);
    }
  }

  // Answers comparisons so as to make a quicksort go quadratic. See "test_algo_sorting.cpp".
  struct killer_adversary {
    std::vector<int> values;
    int solid = 0;
    int candidate = 0;
    int gas;
    long comparisons = 0;

    explicit killer_adversary(const int count) :
      values(static_cast<std::size_t>(count), count + 1), gas(count + 1) {
    }

    auto at(const int i) -> int& { return values[static_cast<std::size_t>(i)]; }

    auto compare(const int x, const int y) -> bool {
      ++comparisons;
      if (at(x) == gas and at(y) == gas) { at(x == candidate ? x : y) = solid++; }
      if (at(x) == gas) { candidate = x; }
      else if (at(y) == gas) { candidate = y; }
      return at(x) < at(y);
    }
  };
}

TEST(GenexSelection, MatchesSorting) {
  for (auto pattern = 0; pattern < patterns; ++pattern) {
    for (const auto count : lengths) {
      const auto ints = make_ints(pattern, count);
      check_selection<int>(ints, [](const int x) { return x; });
      check_selection<int>(ints, [](const int x) { return x; }, std::greater{});
      check_selection<double>(ints, [](const int x) { return x * 0.5; });
      if (count <= 400) { check_selection<std::string>(ints, [](const int x) { return std::to_string(x) + "-padding-to-allocate-it"; }); }
    }
  }
}

TEST(GenexSelection, MoveOnlyElements) {
  for (const auto count : {10uz, 1000uz}) {
    for (const auto wanted : {3z, 9z}) {
      auto data = std::vector<std::unique_ptr<int>>();
      for (const auto x : make_ints(0, count)) { data.push_back(std::make_unique<int>(x)); }
      const auto value = [](const std::unique_ptr<int> &p) { return *p; };
      genex::nth_element(data, data.begin() + wanted, {}, value);
      genex::partial_sort(data, data.begin() + wanted, {}, value);
      auto exp = make_ints(0, count);
      std::sort(exp.begin(), exp.end());
      for (auto i = 0z; i < wanted; ++i) { EXPECT_EQ(*data[static_cast<std::size_t>(i)], exp[static_cast<std::size_t>(i)]); }
    }
  }
}

TEST(GenexSelection, OtherRanges) {
  auto deque = std::deque{5, 3, 1, 4, 2};
  genex::partial_sort(deque, deque.begin() + 2);
  EXPECT_EQ(deque[0], 1);
  EXPECT_EQ(deque[1], 2);

  auto bits = std::vector{true, false, true, false};
  genex::nth_element(bits, bits.begin() + 1);
  EXPECT_FALSE(bits[0]);
  EXPECT_FALSE(bits[1]);

  auto keys = std::vector<keyed>{{3, 0}, {1, 1}, {2, 2}};
  genex::nth_element(keys.begin(), keys.begin() + 1, keys.end(), {}, &keyed::key);
  EXPECT_EQ(keys[1].payload, 2);
}

TEST(GenexSelection, NeverQuadratic) {
  constexpr auto count = 20000;
  for (const auto partial : {false, true}) {
    auto adversary = killer_adversary(count);
    auto data = std::vector<int>(count);
    std::iota(data.begin(), data.end(), 0);
    const auto less = [&](const int a, const int b) { return adversary.compare(a, b); };
    if (partial) { genex::partial_sort(data, data.begin() + count / 2, less); }
    else { genex::nth_element(data, data.begin() + count / 2, less); }
    EXPECT_LT(adversary.comparisons, 12L * count * std::bit_width(static_cast<unsigned>(count)));
  }
}

TEST(GenexIsSorted, EachPosition) {
  const auto check = []<typename Container>(const Container &) {
    using value_t = Container::value_type;
    for (const auto count : {0uz, 1uz, 2uz, 8uz, 9uz, 10uz, 41uz, 42uz, 73uz, 74uz, 120uz}) {
      for (auto at = 1uz; at <= count; ++at) {
        // Equal neighbours are still in order.
        auto values = std::vector<value_t>(count);
        for (auto i = 0uz; i < count; ++i) { values[i] = static_cast<value_t>(i / 2 + 1); }
        if (at < count) { values[at] = value_t{0}; }
        const auto data = Container(values.begin(), values.end());
        EXPECT_EQ(genex::is_sorted(data), at == count) << count << ' ' << at;
      }
      EXPECT_TRUE(genex::is_sorted(Container(count, value_t{1})));
    }
  };
  check(std::vector<int>());
  check(std::vector<unsigned char>());
  check(std::vector<std::int64_t>());
  check(std::vector<double>());
  check(std::deque<int>());
  check(std::forward_list<int>());
}

TEST(GenexIsSorted, ComparatorAndProjection) {
  const auto data = std::vector{5, 3, 3, 1};
  EXPECT_TRUE(genex::is_sorted(data, std::greater{}));
  EXPECT_FALSE(genex::is_sorted(data));
  const auto keys = std::vector<keyed>{{1, 9}, {2, 8}};
  EXPECT_TRUE(genex::is_sorted(keys, {}, &keyed::key));
  EXPECT_FALSE(genex::is_sorted(keys, {}, &keyed::payload));
  EXPECT_TRUE(genex::is_sorted(data.begin() + 1, data.begin() + 3));
}

TEST(GenexEqualRange, EachContainer) {
  const auto check = []<typename Container>(const Container &) {
    for (const auto count : {0uz, 1uz, 2uz, 7uz, 33uz, 200uz}) {
      auto input = make_ints(0, count);
      for (auto &x : input) { x = static_cast<int>(static_cast<unsigned>(x) % (count / 3 + 1)); }
      std::sort(input.begin(), input.end());
      const auto data = Container(input.begin(), input.end());
      for (auto key = -1; key < static_cast<int>(count / 3) + 3; ++key) {
        const auto exp = std::equal_range(data.begin(), data.end(), key);
        const auto found = genex::equal_range(data, key);
        EXPECT_EQ(found.begin(), exp.first);
        EXPECT_EQ(found.end(), exp.second);
      }
    }
  };
  check(std::vector<int>());
  check(std::deque<int>());
  check(std::list<int>());
  check(std::forward_list<int>());
}

TEST(GenexEqualRange, ComparatorAndProjection) {
  const auto keys = std::vector<keyed>{{3, 0}, {2, 1}, {2, 2}, {1, 3}};
  const auto found = genex::equal_range(keys, 2, std::greater{}, &keyed::key);
  EXPECT_EQ(found.size(), 2uz);
  EXPECT_EQ(found.front().payload, 1);
  static_assert(std::is_same_v<decltype(genex::equal_range(std::vector{1}, 1)), genex::dangling>);
}

TEST(GenexMinmaxElement, MatchesMinAndMax) {
  const auto check = []<typename Container>(const Container &) {
    for (auto pattern = 0; pattern < patterns; ++pattern) {
      for (const auto count : lengths) {
        if (count == 0) { continue; }
        const auto ints = make_ints(pattern, count);
        const auto data = Container(ints.begin(), ints.end());
        // The same elements, not only the same values.
        const auto [min, max] = genex::minmax_element(data);
        EXPECT_EQ(&min, &genex::min_element(data));
        EXPECT_EQ(&max, &genex::max_element(data));
      }
    }
  };
  check(std::vector<int>());
  check(std::vector<double>());
  check(std::vector<std::int64_t>());
  check(std::list<int>());
}

TEST(GenexMinmaxElement, ComparatorAndProjection) {
  auto keys = std::vector<keyed>{{2, 0}, {1, 1}, {3, 2}, {1, 3}, {3, 4}};
  const auto by_key = genex::minmax_element(keys, {}, &keyed::key);
  EXPECT_EQ(by_key.min.payload, 1);
  EXPECT_EQ(by_key.max.payload, 2);
  const auto flipped = genex::minmax_element(keys, std::greater{}, &keyed::key);
  EXPECT_EQ(flipped.min.payload, 2);
  EXPECT_EQ(flipped.max.payload, 1);

  by_key.max.key = 9;
  EXPECT_EQ(keys[2].key, 9);
}

// These elements don't outlive the call, so they have to be copied.
TEST(GenexMinmaxElement, Temporaries) {
  const auto from_rvalue = genex::minmax_element(std::vector<std::string>{"b", "a", "c"});
  static_assert(std::is_same_v<decltype(from_rvalue.min), std::string>);
  EXPECT_EQ(from_rvalue.min, "a");
  EXPECT_EQ(from_rvalue.max, "c");

  const auto data = std::vector{1, 2, 3};
  const auto doubled = genex::minmax_element(data | genex::views::transform([](const int x) { return x * -2; }));
  EXPECT_EQ(doubled.min, -6);
  EXPECT_EQ(doubled.max, -2);
}

static_assert([] {
  auto data = std::array{5, 2, 4, 1, 3};
  genex::nth_element(data, data.begin() + 2);
  if (data[2] != 3) { return false; }
  genex::partial_sort(data, data.begin() + 2);
  const auto [min, max] = genex::minmax_element(data);
  constexpr auto sorted = std::array{1, 2, 2, 3};
  return data[0] == 1 and data[1] == 2 and min == 1 and max == 5
    and genex::is_sorted(sorted) and not genex::is_sorted(std::array{2, 1})
    and genex::equal_range(sorted, 2).size() == 2;
}());
