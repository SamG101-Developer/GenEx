#include <gtest/gtest.h>

import genex.to_container;
import genex.views.iota;

TEST(GenexViewsIota, StandardRange) {
  const auto it = genex::views::iota(10uz, 16uz, 2uz)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::size_t>{10, 12, 14};
  EXPECT_EQ(it, exp);
}

TEST(GenexViewsIota, StandardRangeStepJustOver) {
  const auto it = genex::views::iota(10uz, 17uz, 2uz)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::size_t>{10, 12, 14, 16};
  EXPECT_EQ(it, exp);
}

TEST(GenexViewsIota, NoLo) {
  const auto it = genex::views::iota(8uz)
    | genex::to<std::vector>();
  const auto exp = std::vector<std::size_t>{0, 1, 2, 3, 4, 5, 6, 7};
  EXPECT_EQ(it, exp);
}

// The distance between these is too big for the type itself.
TEST(GenexViewsIota, SizeOfTheWholeType) {
  using limits = std::numeric_limits<int>;
  using wide = std::numeric_limits<std::uint64_t>;
  EXPECT_EQ(genex::views::iota(limits::min(), limits::max()).size(), 4294967295uz);
  EXPECT_EQ(genex::views::iota(limits::min(), limits::max(), 2).size(), 2147483648uz);
  EXPECT_EQ(genex::views::iota(std::uint64_t{0}, wide::max(), std::uint64_t{2}).size(), std::size_t{1} << 63);
  static_assert(genex::views::iota(limits::min(), limits::max()).size() == 4294967295uz);
}

TEST(GenexViewsIota, NegativeToPositive) {
  EXPECT_EQ(genex::views::iota(-3, 4, 3) | genex::to<std::vector>(), (std::vector{-3, 0, 3}));
  EXPECT_EQ(genex::views::iota(-5, -3) | genex::to<std::vector>(), (std::vector{-5, -4}));
  EXPECT_EQ(genex::views::iota(3, -3).size(), 0uz);
}
