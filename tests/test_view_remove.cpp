#include <gtest/gtest.h>
#include <vector>

import genex.to_container;
import genex.views.remove;
import genex.views.remove_if;

TEST(GenexViewsRemove, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::remove(5)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsRemove, VecInputMultiple) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::remove(5)
    | genex::views::remove(6)
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsRemoveIf, VecInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::remove_if([](auto x) { return x > 5; })
    | genex::to<std::vector>();
  const auto exp = std::vector{0, 1, 2, 3, 4, 5};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsRemoveIf, VecInputMultiple) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  const auto rng = vec
    | genex::views::remove_if([](auto x) { return x > 5; })
    | genex::views::remove_if([](auto x) { return x < 3; })
    | genex::to<std::vector>();
  const auto exp = std::vector{3, 4, 5};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsRemove, ToContainerAcrossBlocks) {
  for (const auto size : {0, 1, 255, 256, 257, 512, 1000}) {
    for (const auto divisor : {1, 2, 7, 5000}) {
      auto vec = std::vector<int>();
      for (auto i = 0; i < size; ++i) { vec.push_back(i * 31 % 1009 % divisor); }
      auto exp = std::vector<int>();
      for (const auto x : vec) { if (x != 0) { exp.push_back(x); } }

      EXPECT_EQ(vec | genex::views::remove(0) | genex::to<std::vector>(), exp);
      EXPECT_EQ(vec | genex::views::remove(0l) | genex::to<std::vector>(), exp);
      EXPECT_EQ(vec | genex::views::remove_if([](const int x) { return x == 0; }) | genex::to<std::vector>(), exp);
    }
  }
}

TEST(GenexViewsRemove, ToContainerThroughAProjection) {
  struct point { int x; int y; };
  auto vec = std::vector<point>{{0, 1}, {1, 2}, {0, 3}, {2, 4}};
  const auto ys = [](const std::vector<point> &points) {
    auto out = std::vector<int>();
    for (const auto &p : points) { out.push_back(p.y); }
    return out;
  };

  EXPECT_EQ(ys(vec | genex::views::remove(0, &point::x) | genex::to<std::vector>()), (std::vector{2, 4}));
  EXPECT_EQ(ys(vec | genex::views::remove_if([](const int x) { return x == 0; }, &point::x) | genex::to<std::vector>()), (std::vector{2, 4}));
}
