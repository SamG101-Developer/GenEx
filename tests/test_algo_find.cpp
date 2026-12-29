#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <limits>
#include <vector>

import genex.algorithms.contains;
import genex.algorithms.find;
import genex.algorithms.find_if;
import genex.algorithms.find_if_not;
import genex.algorithms.find_last;
import genex.algorithms.find_last_if;
import genex.algorithms.find_last_if_not;
import genex.iterators.distance;
import genex.views.materialize;
import genex.views.view;

TEST(GenexAlgosFind, FindElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto it = genex::find(vec, 4);
  EXPECT_EQ(*it, 4);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 3);
}

TEST(GenexAlgosFind, FindElementNotExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto it = genex::find(vec, 10);
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFind, FindElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6} | genex::views::view | genex::views::materialize;
  const auto it = genex::find(vec, 4);
  EXPECT_EQ(*it, 4);
}

TEST(GenexAlgosFindLast, FindLastElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 4};
  const auto it = genex::find_last(vec, 4);
  EXPECT_EQ(*it, 4);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 6);
}

TEST(GenexAlgosFindLast, FindLastElementNotExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto it = genex::find_last(vec, 10);
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFindLast, FindLastElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 4} | genex::views::view | genex::views::materialize;
  const auto it = genex::find_last(vec, 4);
  EXPECT_EQ(*it, 4);
}

TEST(GenexAlgosFindIf, FindIfElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto it = genex::find_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 2);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 1);
}

TEST(GenexAlgosFindIf, FindIfElementNotExists) {
  auto vec = std::vector{1, 3, 5, 7};
  const auto it = genex::find_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFindIf, FindIfElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6} | genex::views::view | genex::views::materialize;
  const auto it = genex::find_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 2);
}

TEST(GenexAlgosFindLastIf, FindLastIfElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 4};
  const auto it = genex::find_last_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 4);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 6);
}

TEST(GenexAlgosFindLastIf, FindLastIfElementNotExists) {
  auto vec = std::vector{1, 3, 5, 7};
  const auto it = genex::find_last_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFindLastIf, FindLastIfElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 4} | genex::views::view | genex::views::materialize;
  const auto it = genex::find_last_if(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 4);
}

TEST(GenexAlgosFindIfNot, FindIfNotElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6};
  const auto it = genex::find_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 1);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 0);
}

TEST(GenexAlgosFindIfNot, FindIfNotElementNotExists) {
  auto vec = std::vector{2, 4, 6, 8};
  const auto it = genex::find_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFindIfNot, FindIfNotElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6} | genex::views::view | genex::views::materialize;
  const auto it = genex::find_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 1);
}

TEST(GenexAlgosFindLastIfNot, FindLastIfNotElementExists) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 3};
  const auto it = genex::find_last_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 3);
  EXPECT_EQ(genex::iterators::distance(vec.begin(), it), 6);
}

TEST(GenexAlgosFindLastIfNot, FindLastIfNotElementNotExists) {
  auto vec = std::vector{2, 4, 6, 8};
  const auto it = genex::find_last_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(it, vec.end());
}

TEST(GenexAlgosFindLastIfNot, FindLastIfNotElementExistsInGenerator) {
  auto vec = std::vector{1, 2, 3, 4, 5, 6, 3} | genex::views::view | genex::views::materialize;
  const auto it = genex::find_last_if_not(vec, [](const int v) { return v % 2 == 0; });
  EXPECT_EQ(*it, 3);
}

// These have to match what comparing each element to the value would give, whichever way the types convert.
TEST(GenexAlgosFind, OtherIntegerTypes) {
  const auto bytes = std::vector<unsigned char>{1, 255, 3};
  EXPECT_EQ(genex::find(bytes, 255) - bytes.begin(), 1);
  EXPECT_EQ(genex::find(bytes, 257), bytes.end());
  EXPECT_EQ(genex::find(bytes, -1), bytes.end());

  const auto chars = std::vector<signed char>{1, -1, 3};
  EXPECT_EQ(genex::find(chars, -1) - chars.begin(), 1);
  EXPECT_EQ(genex::find(chars, 255), chars.end());

  const auto uints = std::vector<unsigned>{1, 4294967295u};
  EXPECT_EQ(genex::find(uints, -1) - uints.begin(), 1);
  EXPECT_EQ(genex::find(uints, -1ll), uints.end());
}

namespace {
  // Puts the value at every position of every size, which covers a match in each part of a block and in none.
  template <typename T, typename E>
  auto expect_found_everywhere(const E value) -> void {
    for (const auto size : {0uz, 1uz, 7uz, 8uz, 9uz, 39uz, 40uz, 41uz, 71uz, 72uz, 73uz, 150uz}) {
      auto vec = std::vector<T>(size, T{1});
      EXPECT_EQ(genex::find(vec, value), vec.end());
      EXPECT_FALSE(genex::contains(vec, value));
      for (auto i = size; i-- > 0;) {
        // Going backwards leaves every later position matching too, and the first is the one to find.
        vec[i] = static_cast<T>(value);
        EXPECT_EQ(genex::find(vec, value) - vec.begin(), static_cast<std::ptrdiff_t>(i));
        EXPECT_TRUE(genex::contains(vec, value));
      }
    }
  }
}

TEST(GenexAlgosFind, EveryPositionInABlock) {
  expect_found_everywhere<short>(short{7});
  expect_found_everywhere<short>(-7);
  expect_found_everywhere<unsigned short>(65535);
  expect_found_everywhere<char16_t>(u'x');
  expect_found_everywhere<float>(0.5f);
  expect_found_everywhere<float>(0.5);
  expect_found_everywhere<float>(7);
  expect_found_everywhere<double>(0.1);
  expect_found_everywhere<double>(7);
  expect_found_everywhere<long long>(7);
}

TEST(GenexAlgosFind, FloatsCompareByValue) {
  const auto nan = std::numeric_limits<float>::quiet_NaN();
  auto vec = std::vector<float>(100, nan);
  EXPECT_EQ(genex::find(vec, nan), vec.end());
  vec[60] = -0.0f;
  EXPECT_EQ(genex::find(vec, 0.0f) - vec.begin(), 60);
  EXPECT_EQ(genex::find(vec, 0) - vec.begin(), 60);

  // This is too precise for a float to be equal to, however close one gets.
  vec[70] = 0.1f;
  EXPECT_EQ(genex::find(vec, 0.1), vec.end());
  EXPECT_EQ(genex::find(vec, 0.1f) - vec.begin(), 70);
  EXPECT_EQ(genex::find(vec, 1e300), vec.end());
}

TEST(GenexAlgosFind, ShortsAndWiderIntegers) {
  const auto shorts = std::vector<short>(100, -1);
  EXPECT_EQ(genex::find(shorts, 65535), shorts.end());
  EXPECT_EQ(genex::find(shorts, -1), shorts.begin());
  const auto ushorts = std::vector<unsigned short>(100, 65535);
  EXPECT_EQ(genex::find(ushorts, -1), ushorts.end());
  EXPECT_EQ(genex::find(ushorts, 65535), ushorts.begin());
}

static_assert([] {
  const auto arr = std::array{1.0, 2.0, 3.0};
  return genex::find(arr, 2.0) - arr.begin() == 1 and genex::find(arr, 9.0) == arr.end();
}());
