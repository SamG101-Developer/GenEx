#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

import genex.to_container;
import genex.views.set_algorithms;

namespace {
  // Every pair of sorted ranges with up to six elements, including repeated ones, checked against the standard
  // library. Trivial elements and strings are iterated over differently, so "make" picks which to test.
  template <typename Make>
  auto check_against_std(Make make) -> void {
    using T = decltype(make(0));
    for (auto mask = 0u; mask < 4096u; ++mask) {
      auto a = std::vector<T>();
      auto b = std::vector<T>();
      for (auto i = 0; i < 6; ++i) {
        if (mask >> i & 1u) { a.push_back(make(i / 2)); }
        if (mask >> (i + 6) & 1u) { b.push_back(make(i / 2)); }
      }

      auto exp = std::vector<T>();
      std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(exp));
      ASSERT_EQ(a | genex::views::set_union(b) | genex::to<std::vector>(), exp) << mask;

      exp.clear();
      std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(exp));
      ASSERT_EQ(a | genex::views::set_intersection(b) | genex::to<std::vector>(), exp) << mask;

      exp.clear();
      std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(exp));
      ASSERT_EQ(a | genex::views::set_difference(b) | genex::to<std::vector>(), exp) << mask;

      exp.clear();
      std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(exp));
      ASSERT_EQ(a | genex::views::set_symmetric_difference(b) | genex::to<std::vector>(), exp) << mask;
    }
  }
}

TEST(GenexViewsSetAlgorithms, ExhaustiveInts) {
  check_against_std([](const int i) { return i; });
}

TEST(GenexViewsSetAlgorithms, ExhaustiveStrings) {
  check_against_std([](const int i) { return std::string(20, static_cast<char>('a' + i)); });
}
