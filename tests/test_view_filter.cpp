#include <gtest/gtest.h>
#include <tuple>
#include <list>
#include <iterator>
#include <functional>
#include <array>
#include <vector>

import genex.algorithms.find_last;
import genex.algorithms.minmax_element;
import genex.to_container;
import genex.views.cartesian_product;
import genex.views.chunk;
import genex.views.filter;
import genex.views.generate;
import genex.views.in;
import genex.views.remove;
import genex.views.remove_if;
import genex.views.reverse;
import genex.views.take_while;
import genex.views.transform;

struct TestStruct {
  std::string a;
  std::uint32_t b;

  auto operator==(const TestStruct &other) const -> bool {
    return a == other.a
    and b == other.b;
  }
};

TEST(GenexViewsFilter, VecInput) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};

  const auto rng = vec
    | genex::views::filter([](auto x) { return x % 2 == 0; })
    | genex::to<std::vector>();
  const auto exp = std::vector{2, 4, 6};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, GenInput) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};

  const auto rng = vec
    | genex::views::filter([](auto x) { return x % 2 == 0; })
    | genex::views::filter([](auto x) { return x < 5; })
    | genex::to<std::vector>();
  const auto exp = std::vector{2, 4};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, VecInputStruct) {
  auto vec = std::vector{
    TestStruct{"one", 1}, TestStruct{"two", 2}, TestStruct{"three", 3}, TestStruct{"four", 4},
    TestStruct{"five", 5}, TestStruct{"six", 6}
  };

  const auto rng = vec
    | genex::views::filter([](const auto &x) { return x.b % 2 == 0; })
    | genex::to<std::vector>();
  const auto exp = std::vector{TestStruct{"two", 2}, TestStruct{"four", 4}, TestStruct{"six", 6}};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, VecInputPointer) {
  auto a = TestStruct{"one", 1};
  auto b = TestStruct{"two", 2};
  auto c = TestStruct{"three", 3};
  auto d = TestStruct{"four", 4};
  auto e = TestStruct{"five", 5};
  auto vec = std::vector{&a, &b, &c, &d, &e};

  const auto rng = vec
    | genex::views::filter([](const auto *x) { return x->b % 2 == 0; })
    | genex::to<std::vector>();
  const auto exp = std::vector{&b, &d};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, VecWithProj) {
  auto vec = std::vector{
    TestStruct{"one", 1}, TestStruct{"two", 2}, TestStruct{"three", 3}, TestStruct{"four", 4},
    TestStruct{"five", 5}, TestStruct{"six", 6}
  };

  const auto rng = vec
    | genex::views::filter([](auto x) { return x % 2 == 0; }, &TestStruct::b)
    | genex::to<std::vector>();
  const auto exp = std::vector{TestStruct{"two", 2}, TestStruct{"four", 4}, TestStruct{"six", 6}};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, IterInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6};
  const auto it_begin = vec.begin();
  const auto it_end = vec.end();
  const auto rng = genex::views::filter(it_begin, it_end, [](auto x) { return x % 2 == 0; }) | genex::to<std::vector>();
  const auto exp = std::vector{0, 2, 4, 6};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsFilter, ToContainerAcrossBlocks) {
  for (const auto size : {0, 1, 255, 256, 257, 512, 1000}) {
    for (const auto divisor : {1, 2, 7, 5000}) {
      auto vec = std::vector<int>();
      for (auto i = 0; i < size; ++i) { vec.push_back(i * 31 % 1009); }
      auto exp = std::vector<int>();
      for (const auto x : vec) { if (x % divisor == 0) { exp.push_back(x); } }

      const auto matches = [divisor](const int x) { return x % divisor == 0; };
      EXPECT_EQ(vec | genex::views::filter(matches) | genex::to<std::vector>(), exp);
      EXPECT_EQ(vec | genex::views::filter(matches) | genex::to<std::vector<long>>(), std::vector<long>(exp.begin(), exp.end()));
    }
  }
}

TEST(GenexViewsFilter, ToContainerCallsThePredicateOncePerElement) {
  auto vec = std::vector<int>(1000, 1);
  auto calls = 0;
  const auto rng = vec
    | genex::views::filter([&calls](const int) { return ++calls % 2 == 0; })
    | genex::to<std::vector>();
  EXPECT_EQ(calls, 1000);
  EXPECT_EQ(rng.size(), 500uz);
}

static_assert([] {
  const auto arr = std::array{1, 2, 3, 4, 5};
  return (arr | genex::views::filter([](const int x) { return x % 2 == 0; }) | genex::to<std::vector>()) == std::vector{2, 4};
}());

namespace {
  constexpr auto is_even = [](const int x) { return x % 2 == 0; };
}

// It can be read more than once if what it's made from can be.
TEST(GenexViewsFilter, IntoMultiPassViews) {
  auto vec = std::vector{1, 2, 3, 4, 6, 7, 8};
  auto chunks = std::vector<std::vector<int>>();
  for (auto chunk : vec | genex::views::filter(is_even) | genex::views::chunk(2)) {
    chunks.push_back(chunk | genex::to<std::vector>());
  }
  EXPECT_EQ(chunks, (std::vector<std::vector<int>>{{2, 4}, {6, 8}}));

  auto tens = std::vector{10, 20};
  const auto pairs = genex::views::cartesian_product(tens, vec | genex::views::filter([](const int x) { return x < 3; }))
    | genex::to<std::vector>();
  EXPECT_EQ(pairs, (std::vector<std::tuple<int, int>>{{10, 1}, {10, 2}, {20, 1}, {20, 2}}));

  const auto evens = vec | genex::views::filter(is_even);
  const auto [min, max] = genex::minmax_element(evens);
  EXPECT_EQ(min, 2);
  EXPECT_EQ(max, 8);

  auto once = genex::views::generate_n([] { return 1; }, 2) | genex::views::filter(is_even);
  static_assert(std::bidirectional_iterator<decltype(evens.begin())>);
  static_assert(not std::forward_iterator<decltype(once.begin())>);
}

// The first and last elements are both left out, as those are the ones that could be walked past.
TEST(GenexViewsFilter, Reversed) {
  const auto check = []<typename Rng>(Rng rng) {
    const auto exp = std::vector{4, 2};
    const auto is_odd = std::not_fn(is_even);
    const auto reversed = [](auto view) { return view | genex::views::reverse | genex::to<std::vector>(); };
    EXPECT_EQ(reversed(rng | genex::views::filter(is_even)), exp);
    EXPECT_EQ(reversed(rng | genex::views::remove_if(is_odd)), exp);
    EXPECT_EQ(reversed(rng | genex::views::filter(is_even) | genex::views::filter(is_even)), exp);
    EXPECT_EQ(reversed(rng | genex::views::in(std::vector{2, 4})), exp);
    EXPECT_EQ(reversed(rng | genex::views::remove(1) | genex::views::remove(3) | genex::views::remove(5)), exp);
    EXPECT_TRUE(reversed(rng | genex::views::filter([](int) { return false; })).empty());

    const auto doubled = rng
      | genex::views::filter(is_even)
      | genex::views::transform([](const int x) { return x * 2; })
      | genex::views::reverse;
    EXPECT_EQ(doubled | genex::to<std::vector>(), (std::vector{8, 4}));
    EXPECT_EQ(Rng(rng) | genex::views::filter(is_even) | genex::views::reverse | genex::to<std::vector>(), exp);
  };
  check(std::vector{1, 2, 3, 4, 5});
  check(std::list{1, 2, 3, 4, 5});
}

TEST(GenexViewsFilter, FindsTheLast) {
  auto vec = std::vector{2, 3, 2, 5};
  const auto evens = vec | genex::views::filter(is_even);
  EXPECT_EQ(&*genex::find_last(evens, 2), &vec[2]);
  EXPECT_TRUE(genex::find_last(evens, 5) == evens.end());
}

// Anything that counts the elements before copying them tests them all twice.
TEST(GenexViewsFilter, OnlyTestsEachElementOnce) {
  auto vec = std::vector<int>(100, 2);
  auto calls = 0;
  const auto counts = [&calls](const int x) { ++calls; return x % 2 == 0; };
  const auto expect_once = [&](auto make_view) {
    calls = 0;
    EXPECT_EQ((make_view() | genex::to<std::vector>()).size(), 100uz);
    EXPECT_EQ(calls, 100);
  };
  const auto itself = [](int &x) -> int& { return x; };
  const auto negated = [](const int x) { return -x; };
  expect_once([&] { return vec | genex::views::filter(counts); });
  expect_once([&] { return vec | genex::views::filter(counts) | genex::views::transform(itself); });
  expect_once([&] {
    return vec
      | genex::views::filter(counts)
      | genex::views::transform(itself)
      | genex::views::transform(negated);
  });
  expect_once([&] { return vec | genex::views::filter(counts) | genex::views::take_while([](int) { return true; }); });
}
