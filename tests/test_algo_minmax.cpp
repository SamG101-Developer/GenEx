#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <random>
#include <vector>

import genex.algorithms.min_element;
import genex.algorithms.max_element;

TEST(GenexAlgosMinMax, MinVec) {
  auto vec = std::vector{5, 3, 8, 1, 4, 7, 2, 6};

  const auto res = genex::min_element(vec);
  EXPECT_EQ(res, 1);
}

TEST(GenexAlgosMinMax, MinVec1Elem) {
  auto vec = std::vector{42};

  const auto res = genex::min_element(vec);
  EXPECT_EQ(res, 42);
}

TEST(GenexAlgosMinMax, MaxVec) {
  auto vec = std::vector{5, 3, 8, 1, 4, 7, 2, 6};

  const auto res = genex::max_element(vec);
  EXPECT_EQ(res, 8);
}

TEST(GenexAlgosMinMax, MaxVec1Elem) {
  auto vec = std::vector{42};

  const auto res = genex::max_element(vec);
  EXPECT_EQ(res, 42);
}

namespace {
  template <typename T>
  struct keyed {
    T key;
    int other;
  };

  // Few distinct values, so that there are ties, and the first of them is the one to find. The lengths go either side
  // of the blocks that integers are searched in.
  template <typename T>
  auto expect_first_extremes() -> void {
    auto engine = std::mt19937(1);
    for (const auto size : {1uz, 2uz, 3uz, 7uz, 8uz, 31uz, 255uz, 256uz, 257uz, 511uz, 512uz, 513uz, 1000uz}) {
      for (const auto distinct : {1u, 3u, 100u}) {
        auto vec = std::vector<T>(size);
        auto keys = std::vector<keyed<T>>(size);
        for (auto i = 0uz; i < size; ++i) {
          vec[i] = static_cast<T>(static_cast<T>(engine() % distinct) - static_cast<T>(distinct / 2));
          keys[i] = {vec[i], static_cast<int>(i)};
        }

        const auto max = std::max_element(vec.begin(), vec.end()) - vec.begin();
        const auto min = std::min_element(vec.begin(), vec.end()) - vec.begin();
        EXPECT_EQ(&genex::max_element(vec) - vec.data(), max);
        EXPECT_EQ(&genex::min_element(vec) - vec.data(), min);
        EXPECT_EQ(genex::max_element(keys, {}, &keyed<T>::key).other, max);
        EXPECT_EQ(genex::min_element(keys, {}, &keyed<T>::key).other, min);
      }
    }
  }
}

TEST(GenexAlgosMinMax, FindsTheFirstOfEquals) {
  expect_first_extremes<signed char>();
  expect_first_extremes<short>();
  expect_first_extremes<int>();
  expect_first_extremes<unsigned>();
  expect_first_extremes<std::int64_t>();
  expect_first_extremes<std::uint64_t>();
  expect_first_extremes<double>();
}

TEST(GenexAlgosMinMax, ExtremeAtEveryPosition) {
  for (auto i = 0uz; i < 600; ++i) {
    auto vec = std::vector(600, 0);
    vec[i] = 1;
    EXPECT_EQ(&genex::max_element(vec), &vec[i]);
    vec[i] = -1;
    EXPECT_EQ(&genex::min_element(vec), &vec[i]);
  }
}

TEST(GenexAlgosMinMax, LimitsOfTheType) {
  constexpr auto lowest = std::numeric_limits<int>::min();
  constexpr auto highest = std::numeric_limits<int>::max();
  const auto all_lowest = std::vector(300, lowest);
  const auto all_highest = std::vector(300, highest);
  EXPECT_EQ(&genex::max_element(all_lowest), all_lowest.data());
  EXPECT_EQ(&genex::min_element(all_highest), all_highest.data());

  const auto both = std::vector{0, highest, lowest, highest, lowest};
  EXPECT_EQ(&genex::max_element(both), &both[1]);
  EXPECT_EQ(&genex::min_element(both), &both[2]);
}

TEST(GenexAlgosMinMax, ResultCanBeWrittenThrough) {
  auto vec = std::vector{1, 3, 2};
  genex::max_element(vec) = 0;
  genex::min_element(vec) = 5;
  EXPECT_EQ(vec, (std::vector{1, 5, 2}));
}

TEST(GenexAlgosMinMax, ListsAndCustomComparisons) {
  const auto list = std::list{2, 5, 1, 5};
  EXPECT_EQ(&genex::max_element(list), &*std::next(list.begin()));
  EXPECT_EQ(genex::min_element(list), 1);

  const auto vec = std::vector{-3, 2, 3};
  const auto larger = [](const int a, const int b) { return a * a > b * b; };
  EXPECT_EQ(genex::max_element(vec, larger), -3);
}

static_assert([] {
  auto arr = std::array<int, 300>();
  arr[270] = 7;
  arr[280] = 7;
  arr[10] = -7;
  return &genex::max_element(arr) == &arr[270] and &genex::min_element(arr) == &arr[10];
}());
