#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.chunk;
import genex.views.filter;
import genex.views.join;
import genex.views.join_with;
import genex.views.transform;

TEST(GenexViewsJoin, VecInput) {
  auto vec = std::vector<std::vector<int>>{{1, 2, 3}, {4, 5}, {6}};
  const auto rng = vec
    | genex::views::join
    | genex::to<std::vector>();
  const auto exp = std::vector<int>{1, 2, 3, 4, 5, 6};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsJoin, StrInput) {
  auto vec = std::vector<std::string>{"hello", "world", "!"};
  const auto rng = vec
    | genex::views::join
    | genex::to<std::vector>();
  const auto exp = std::vector{'h', 'e', 'l', 'l', 'o', 'w', 'o', 'r', 'l', 'd', '!'};
  EXPECT_EQ(rng, exp);

  const auto str = rng
    | genex::to<std::string>();

  const auto exp_str = std::string{"helloworld!"};
  EXPECT_EQ(str, exp_str);
}

TEST(GenexViewsJoinWith, VecInput) {
  auto vec = std::vector<std::vector<int>>{{1, 2, 3}, {4, 5}, {6}};

  const auto rng = vec
    | genex::views::join_with(0)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 0, 4, 5, 0, 6};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsJoinWith, VecStrInput) {
  auto vec = std::vector<std::string>{"hello", "world", "!"};

  const auto rng = vec
    | genex::views::join_with(' ')
    | genex::to<std::string>();
  const auto exp = std::string{"hello world !"};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsJoin, IteratorEquality) {
  auto vec = std::vector<std::vector<int>>{{1, 2}, {}, {3}};
  const auto rng = vec | genex::views::join;
  const auto first = rng.begin();
  auto other = rng.begin();

  EXPECT_TRUE(first == other);
  ++other;
  EXPECT_FALSE(first == other);

  auto end1 = rng.begin();
  auto end2 = rng.begin();
  for (auto i = 0; i < 3; ++i) { ++end1; ++end2; }
  EXPECT_TRUE(end1 == rng.end());
  EXPECT_TRUE(end1 == end2);
}

TEST(GenexViewsJoinWith, IteratorEquality) {
  auto vec = std::vector<std::vector<int>>{{1, 2}, {3}};
  const auto rng = vec | genex::views::join_with(0);

  // Positions: 1, 2, the separator, 3. Each only equals itself.
  auto a = rng.begin();
  for (auto i = 0; i < 4; ++i, ++a) {
    auto b = rng.begin();
    for (auto j = 0; j < 4; ++j, ++b) { EXPECT_EQ(a == b, i == j) << i << ' ' << j; }
  }
}

TEST(GenexViewsJoin, InnerRangeSizes) {
  for (const auto size : {1uz, 3uz, 8uz, 30uz}) {
    auto vec = std::vector<std::vector<int>>();
    auto exp = std::vector<int>();
    for (auto i = 0; i < 9; ++i) {
      vec.emplace_back(i % 3 == 0 ? 0uz : size, i);
      exp.insert(exp.end(), vec.back().begin(), vec.back().end());
    }
    EXPECT_EQ(vec | genex::views::join | genex::to<std::vector>(), exp);
  }
}

// The inner ranges are views made on the fly, not elements that already exist.
TEST(GenexViewsJoin, PrvalueViews) {
  auto vec = std::vector<int>(25);
  for (auto i = 0uz; i < vec.size(); ++i) { vec[i] = static_cast<int>(i); }
  EXPECT_EQ(vec | genex::views::chunk(4) | genex::views::join | genex::to<std::vector>(), vec);
}

// And here they're containers, which the iterator has to keep alive.
TEST(GenexViewsJoin, PrvalueContainers) {
  auto vec = std::vector{1, 2, 3};
  const auto rng = vec
    | genex::views::transform([](const int n) { return std::vector<int>(static_cast<std::size_t>(n), n); })
    | genex::views::join
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (std::vector{1, 2, 2, 3, 3, 3}));
}

namespace {
  // The lengths go either side of where an inner range is added all at once.
  template <typename T, typename Inner = std::vector<T>, typename Outer = std::vector<Inner>>
  auto expect_joined() -> void {
    auto nested = Outer();
    auto exp = std::vector<T>();
    for (const auto size : {0, 1, 7, 8, 9, 0, 0, 100, 3, 0}) {
      auto inner = std::vector<T>();
      for (auto i = 0; i < size; ++i) { inner.push_back(static_cast<T>(exp.size() + inner.size())); }
      exp.insert(exp.end(), inner.begin(), inner.end());
      nested.push_back(Inner(inner.begin(), inner.end()));
    }

    auto walked = std::vector<T>();
    for (const auto &x : nested | genex::views::join) { walked.push_back(x); }
    EXPECT_EQ(walked, exp);
    EXPECT_EQ(nested | genex::views::join | genex::to<std::vector>(), exp);
    EXPECT_EQ(nested | genex::views::join | genex::to<std::deque>(), std::deque<T>(exp.begin(), exp.end()));
    EXPECT_EQ(nested | genex::views::join | genex::to<std::set>(), std::set<T>(exp.begin(), exp.end()));
    EXPECT_EQ(
      nested | genex::views::join | genex::to<std::vector<long double>>(), std::vector<long double>(exp.begin(), exp.end()));
  }
}

TEST(GenexViewsJoin, ToContainerAcrossLengths) {
  expect_joined<int>();
  expect_joined<char, std::string>();
  expect_joined<double>();
  expect_joined<int, std::vector<int>, std::list<std::vector<int>>>();
  expect_joined<int, std::list<int>>();
  expect_joined<int, std::deque<int>>();
}

TEST(GenexViewsJoin, ToAString) {
  const auto words = std::vector<std::string_view>{"a", "", "longer than eight", "bc"};
  EXPECT_EQ(words | genex::views::join | genex::to<std::string>(), "alonger than eightbc");
}

// These inner ranges only exist while they're being looked at.
TEST(GenexViewsJoin, ToContainerFromInnerTemporaries) {
  auto sizes = std::vector{0, 2, 20, 5, 8};
  const auto rng = sizes
    | genex::views::transform([](const int n) { return std::vector<int>(static_cast<std::size_t>(n), n); })
    | genex::views::join
    | genex::to<std::vector>();
  auto exp = std::vector<int>();
  for (const auto n : sizes) { exp.insert(exp.end(), static_cast<std::size_t>(n), n); }
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsJoin, ToContainerFromAFilteredOuterRange) {
  auto nested = std::vector<std::vector<int>>{{1}, {}, {2, 3, 4, 5, 6, 7, 8, 9, 10}, {}, {11}};
  const auto rng = nested
    | genex::views::filter([](const std::vector<int> &inner) { return not inner.empty(); })
    | genex::views::join
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}));
}

static_assert([] {
  const auto nested = std::array{std::array{1, 2, 3, 4, 5, 6, 7, 8, 9}, std::array{1, 2, 3, 4, 5, 6, 7, 8, 9}};
  return (nested | genex::views::join | genex::to<std::vector>()).size() == 18;
}());

namespace {
  template <typename Nested>
  auto expect_const_joined(const Nested &nested) -> void {
    const auto joined = nested | genex::views::join;
    static_assert(std::is_same_v<decltype(*joined.begin()), const int&>);
    static_assert(std::forward_iterator<decltype(joined.begin())>);

    auto walked = std::vector<int>();
    for (const auto &x : joined) { walked.push_back(x); }
    EXPECT_EQ(walked, (std::vector{1, 2, 3, 4}));
    EXPECT_EQ(joined | genex::to<std::vector>(), walked);
    EXPECT_EQ(joined.size(), 4);

    const auto separated = nested | genex::views::join_with(0) | genex::to<std::vector>();
    EXPECT_EQ(separated, (std::vector{1, 2, 0, 3, 4}));
  }
}

TEST(GenexViewsJoin, ConstInput) {
  expect_const_joined(std::vector<std::vector<int>>{{1, 2}, {}, {3, 4}});
  expect_const_joined(std::vector<std::list<int>>{{1, 2}, {}, {3, 4}});
  expect_const_joined(std::list<std::deque<int>>{{}, {1, 2}, {3, 4}});
  expect_const_joined(std::array{std::array{1, 2}, std::array{3, 4}});
}

// Only the inner ranges are const here.
TEST(GenexViewsJoin, ConstInnerInput) {
  expect_const_joined(std::array<const std::vector<int>, 2>{{{1, 2}, {3, 4}}});
}

TEST(GenexViewsJoin, NonConstInputCanBeWrittenThrough) {
  auto nested = std::vector<std::vector<int>>{{1, 2}, {3}};
  for (auto &x : nested | genex::views::join) { x *= 10; }
  EXPECT_EQ(nested, (std::vector<std::vector<int>>{{10, 20}, {30}}));
}

// The view has to keep each inner range alive itself here.
TEST(GenexViewsJoinWith, InnerTemporaries) {
  auto sizes = std::vector{0, 2, 40, 0, 3};
  const auto rng = sizes
    | genex::views::transform([](const int n) { return std::vector<int>(static_cast<std::size_t>(n), n); })
    | genex::views::join_with(-1);
  static_assert(std::input_iterator<decltype(rng.begin())>);
  static_assert(not std::forward_iterator<decltype(rng.begin())>);

  auto exp = std::vector<int>{2, 2, -1};
  exp.insert(exp.end(), 40, 40);
  exp.insert(exp.end(), {-1, 3, 3, 3});

  auto walked = std::vector<int>();
  for (const auto x : rng) { walked.push_back(x); }
  EXPECT_EQ(walked, exp);
  EXPECT_EQ(rng.size(), std::ssize(exp));
  EXPECT_EQ(rng | genex::to<std::vector>(), exp);
}

// A copy has to be unaffected by the original moving on to another inner range.
TEST(GenexViewsJoinWith, InnerTemporariesWithACopiedIterator) {
  auto sizes = std::vector{2, 3};
  const auto rng = sizes
    | genex::views::transform([](const int n) { return std::vector<int>(static_cast<std::size_t>(n), n); })
    | genex::views::join_with(-1);
  auto it = rng.begin();
  const auto copy = it;
  for (auto i = 0; i < 4; ++i) { ++it; }
  EXPECT_EQ(*it, 3);
  EXPECT_EQ(*copy, 2);
}

// These temporaries are views, so they don't need keeping, and it can still be walked more than once.
TEST(GenexViewsJoinWith, InnerViews) {
  auto vec = std::vector{1, 2, 3, 4, 5};
  const auto rng = vec | genex::views::chunk(2) | genex::views::join_with(0);
  static_assert(std::forward_iterator<decltype(rng.begin())>);
  EXPECT_EQ(rng | genex::to<std::vector>(), (std::vector{1, 2, 0, 3, 4, 0, 5}));
}

// The separator lives in the iterator, so this used to read it after the temporary iterator holding it had gone.
TEST(GenexViewsJoinWith, OutlivesTemporaryIterators) {
  const auto a = std::string(40, 'a');
  const auto sep = std::string(40, '-');
  auto nested = std::vector<std::vector<std::string>>{{a}, {a}};
  const auto rng = nested | genex::views::join_with(sep);
  static_assert(not std::is_reference_v<decltype(*rng.begin())>);
  static_assert(std::forward_iterator<decltype(rng.begin())>);

  auto it = rng.begin();
  ++it;
  auto &&stepped = *it++;
  EXPECT_EQ(stepped, sep);
  EXPECT_EQ(*it, a);
}
