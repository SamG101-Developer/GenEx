#include <gtest/gtest.h>
#include <deque>
#include <list>
#include <tuple>
#include <type_traits>
#include <vector>

import genex.to_container;
import genex.views.concat;

TEST(GenexViewsConcat, VecInput) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};

  const auto rng = genex::views::concat(vec1, vec2)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsConcat, VecInputMulti) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};
  auto vec3 = std::vector{10, 11};

  const auto rng = genex::views::concat(vec1, vec2, vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  EXPECT_EQ(rng, exp);
}

TEST(GenexViewsConcat, VecInputMulti2) {
  auto vec1 = std::vector{1, 2, 3, 4, 5, 6};
  auto vec2 = std::vector{7, 8, 9};
  auto vec3 = std::vector{10, 11};

  const auto rng = genex::views::concat(vec1, vec2, vec3)
    | genex::to<std::vector>();
  const auto exp = std::vector{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  EXPECT_EQ(rng, exp);
}

// These can't be given a capacity up front, unlike a vector.
TEST(GenexViewsConcat, IntoContainersWithoutReserve) {
  auto vec1 = std::vector{1, 2};
  auto vec2 = std::vector{3};
  const auto rng = genex::views::concat(vec1, vec2);
  EXPECT_EQ(rng | genex::to<std::deque>(), (std::deque{1, 2, 3}));
  EXPECT_EQ(rng | genex::to<std::list>(), (std::list{1, 2, 3}));
}

// Having more starts than ends is a failed constraint, and not an error inside of one.
static_assert(not std::is_invocable_v<
  decltype(genex::views::concat), std::tuple<int*, int*>, std::tuple<int*>>);
