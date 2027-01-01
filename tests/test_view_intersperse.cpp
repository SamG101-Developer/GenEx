#include <gtest/gtest.h>
#include <vector>
#include <list>

import genex.to_container;
import genex.views.intersperse;
import genex.views.join;
import genex.views.reverse;
import genex.views.transform;

TEST(GenexViewsIntersperse, VecInput) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto rng = vec
    | genex::views::intersperse(0)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsIntersperse, VecInputTransform) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto rng = vec
    | genex::views::transform([](auto x) { return x + 1; })
    | genex::views::intersperse(0)
    | genex::to<std::vector>();
  const auto exp = std::vector{2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsIntersperse, VecInputTransformString) {
  auto vec = std::vector<std::string>{"a", "b", "c"};
  const auto rng = vec
    | genex::views::transform([](auto x) { return x + "1"; })
    | genex::views::intersperse(std::string("0"))
    | genex::views::join
    | genex::to<std::string>();
  const auto exp = std::string("a10b10c1");
  EXPECT_EQ(rng, exp);
}

// The separator lives in the iterator, so this used to read it after the temporary iterator holding it had gone.
TEST(GenexViewsIntersperse, OutlivesTemporaryIterators) {
  const auto a = std::string(40, 'a');
  const auto sep = std::string(40, '-');
  auto vec = std::vector{a, a};
  const auto rng = vec | genex::views::intersperse(sep);
  static_assert(not std::is_reference_v<decltype(*rng.begin())>);
  static_assert(std::bidirectional_iterator<decltype(rng.begin())>);

  auto it = rng.begin();
  ++it;
  auto &&stepped = *it++;
  EXPECT_EQ(stepped, sep);
  EXPECT_EQ(*it, a);
}

TEST(GenexViewsIntersperse, Reversed) {
  const auto check = []<typename Rng>(Rng rng, const std::vector<int> &exp) {
    EXPECT_EQ(rng | genex::views::intersperse(0) | genex::views::reverse | genex::to<std::vector>(), exp);
  };
  check(std::vector{1, 2, 3}, {3, 0, 2, 0, 1});
  check(std::list{1, 2, 3}, {3, 0, 2, 0, 1});
  check(std::vector{1}, {1});
  check(std::vector<int>(), {});
}
