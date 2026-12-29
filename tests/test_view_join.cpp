#include <gtest/gtest.h>
#include <string>
#include <vector>

import genex.to_container;
import genex.views.chunk;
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
