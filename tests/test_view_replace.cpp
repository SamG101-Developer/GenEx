#include <gtest/gtest.h>

import genex.to_container;
import genex.views.filter;
import genex.views.move;
import genex.views.move_reverse;
import genex.views.replace;
import genex.views.replace_if;
import genex.views.reverse;

TEST(GenexViewsReplace, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  genex::views::replace(5, 9)(vec);

  const auto rng = vec
    | genex::views::replace(5, 9)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 9, 6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsReplace, VecInputMultiple) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::replace(5, 9)
    | genex::views::replace(6, 9)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 9, 9, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsReplaceIf, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::replace_if([](auto x) { return x > 5; }, 9)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 5, 9, 9, 9, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsReplaceIf, VecInputMultiple) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::replace_if([](auto x) { return x > 5; }, 9)
    | genex::views::replace_if([](auto x) { return x < 3; }, 9)
    | genex::to<std::vector>();
  const auto exp = std::vector{9, 9, 9, 3, 4, 5, 9, 9, 9, 9};
  EXPECT_EQ(rng, exp);
}

// The new value lives in the iterator, so these all used to read it after the temporary iterator holding it had gone.
TEST(GenexViewsReplace, OutlivesTemporaryIterators) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec | genex::views::replace(2, -1);
  static_assert(not std::is_reference_v<decltype(*rng.begin())>);
  static_assert(std::random_access_iterator<decltype(rng.begin())>);

  auto it = rng.begin();
  auto &&indexed = it[1];
  EXPECT_EQ(indexed, -1);
  ++it;
  auto &&stepped = *it++;
  EXPECT_EQ(stepped, -1);
  EXPECT_EQ(rng | genex::views::reverse | genex::to<std::vector>(), (std::vector{4, 3, -1, 1}));
}

TEST(GenexViewsReplaceIf, OutlivesTemporaryIterators) {
  const auto even = [](const int x) { return x % 2 == 0; };
  auto vec = std::vector{1, 2, 3, 4};
  const auto rng = vec | genex::views::replace_if(even, -1);
  static_assert(not std::is_reference_v<decltype(*rng.begin())>);

  auto &&indexed = rng.begin()[1];
  EXPECT_EQ(indexed, -1);
  EXPECT_EQ(rng | genex::views::reverse | genex::to<std::vector>(), (std::vector{-1, 3, -1, 1}));
}

// Long enough to be allocated, so that the sanitizers see any use after it's freed.
TEST(GenexViewsReplace, ReversedStrings) {
  const auto a = std::string(40, 'a');
  const auto b = std::string(40, 'b');
  const auto c = std::string(40, 'c');
  auto vec = std::vector{a, b};
  const auto exp = std::vector{c, a};
  EXPECT_EQ(genex::views::replace(vec, b, c) | genex::views::reverse | genex::to<std::vector>(), exp);
  EXPECT_EQ(genex::views::replace(vec, b, c) | genex::views::move_reverse | genex::to<std::vector>(), exp);
  EXPECT_EQ(genex::views::replace(vec, b, c) | genex::views::move | genex::to<std::vector>(), (std::vector{a, c}));
  EXPECT_EQ(vec, (std::vector{a, b}));
}

// A filter's end is a different type to its iterators.
TEST(GenexViewsReplace, SentinelInput) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto big = [](const int x) { return x > 1; };
  const auto odd = [](const int x) { return x % 2 == 1; };
  const auto kept = vec | genex::views::filter(big);
  EXPECT_EQ(kept | genex::views::replace(3, 9) | genex::to<std::vector>(), (std::vector{2, 9, 4}));
  EXPECT_EQ(kept | genex::views::replace_if(odd, 9) | genex::to<std::vector>(), (std::vector{2, 9, 4}));
}

TEST(GenexViewsReplaceIf, CapturingPredicate) {
  auto vec = std::vector{1, 2, 3};
  const auto limit = 1;
  const auto rng = vec
    | genex::views::replace_if([limit](const int x) { return x > limit; }, 9)
    | genex::to<std::vector>();
  EXPECT_EQ(rng, (std::vector{1, 9, 9}));
}

// Each one used to hold two copies of the iterator before it, so this doubled every time.
TEST(GenexViewsReplace, ChainedIteratorSize) {
  auto vec = std::vector{1, 2, 3, 4};
  const auto one = vec | genex::views::replace(1, 9);
  const auto four = one | genex::views::replace(2, 9) | genex::views::replace(3, 9) | genex::views::replace(4, 9);
  EXPECT_LE(sizeof(four.begin()), 4 * sizeof(one.begin()));
  EXPECT_EQ(four | genex::to<std::vector>(), (std::vector{9, 9, 9, 9}));
}
