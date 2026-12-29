#include <gtest/gtest.h>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <random>
#include <string>
#include <string_view>
#include <vector>

import genex.concepts;
import genex.to_container;
import genex.views.split;

TEST(GenexViewsChunk, VecInput) {
  auto vec = std::vector{1, 2, 3, 4, 2, 5};
  const auto rng = vec
    | genex::views::split(2)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::vector<int>>{{1}, {3, 4}, {5}};
  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(rng[i] | genex::to<std::vector>(), exp[i]);
  }
}

TEST(GenexViewsChunk, StrInput) {
  auto str = std::string("aaa/bb/ccc/d");
  const auto rng = str
    | genex::views::split('/')
    | genex::to<std::vector>();
  const auto exp = std::vector<std::string>{"aaa", "bb", "ccc", "d"};
  for (auto i = 0; i < rng.size(); ++i) {
    EXPECT_EQ(rng[i] | genex::to<std::string>(), exp[i]);
  }
}

namespace {
  // Splits by hand, and checks the view gives the same fields whichever way it's read.
  template <typename Rng, typename E>
  auto expect_fields(const Rng &rng, const E elem) -> void {
    using fields_t = std::vector<std::vector<genex::range_value_t<const Rng&>>>;
    auto exp = fields_t();
    auto open = false;
    for (const auto x : rng) {
      if (not open) { exp.emplace_back(); }
      open = not (x == elem);
      if (open) { exp.back().push_back(x); }
    }

    auto view = rng | genex::views::split(elem);
    auto fields = fields_t();
    for (const auto field : view) { fields.emplace_back(field.begin(), field.end()); }
    EXPECT_EQ(fields, exp);
    EXPECT_EQ((view | genex::to<std::vector>()).size(), exp.size());
    if constexpr (requires { view.size(); }) { EXPECT_EQ(static_cast<std::size_t>(view.size()), exp.size()); }
  }

  template <typename T, typename E>
  auto expect_fields_of(const E elem) -> void {
    auto engine = std::mt19937(21);
    // These go either side of the 255 elements that are counted at once.
    for (const auto size : {0, 1, 2, 9, 254, 255, 256, 257, 511, 1000}) {
      for (const auto one_in : {1u, 2u, 5u, 300u}) {
        auto vec = std::vector<T>();
        for (auto i = 0; i < size; ++i) { vec.push_back(engine() % one_in == 0 ? static_cast<T>(elem) : T{1}); }
        expect_fields(vec, elem);
        expect_fields(std::deque<T>(vec.begin(), vec.end()), elem);
        expect_fields(std::forward_list<T>(vec.begin(), vec.end()), elem);
      }
    }
  }
}

TEST(GenexViewsSplit, MatchesSplittingByHand) {
  expect_fields_of<char>('/');
  expect_fields_of<unsigned char>(200);
  expect_fields_of<int>(7);
  expect_fields_of<short>(7);
  expect_fields_of<long long>(7);
  expect_fields_of<float>(0.5f);
  expect_fields_of<double>(7);
}

TEST(GenexViewsSplit, EmptyFields) {
  expect_fields(std::string("/a//b/"), '/');
  expect_fields(std::string("//"), '/');
  expect_fields(std::string("a"), '/');
}

// This only matches if it's still equal once converted, so none of these are separators.
TEST(GenexViewsSplit, SeparatorTooWideForTheElements) {
  const auto bytes = std::vector<unsigned char>{1, 0, 2};
  expect_fields(bytes, 256);
  EXPECT_EQ((bytes | genex::views::split(256)).size(), 1);
}

TEST(GenexViewsSplit, NonTrivialElements) {
  expect_fields(std::vector<std::string>{"a", "-", "b", "c", "-"}, std::string("-"));
}

static_assert([] {
  const auto str = std::string_view("ab,c");
  const auto rng = genex::views::split(str, ',');
  return rng.size() == 2 and (*rng.begin()).size() == 2;
}());
