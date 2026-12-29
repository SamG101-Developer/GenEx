#include <gtest/gtest.h>
#include <vector>

import genex.algorithms.find;
import genex.algorithms.find_if;
import genex.algorithms.find_last;
import genex.algorithms.find_last_if;
import genex.algorithms.find_if_not;
import genex.algorithms.find_last_if_not;
import genex.iterators.distance;
import genex.views.view;
import genex.views.materialize;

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
