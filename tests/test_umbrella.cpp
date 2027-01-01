#include <gtest/gtest.h>

// Only this, as the test is that it's enough by itself.
import genex;
import std;

TEST(GenexUmbrella, ExportsHash) {
  auto m = std::unordered_map<std::string, int, genex::hash<std::string>, std::equal_to<>>{};
  m.emplace("key", 1);
  EXPECT_TRUE(m.contains(std::string_view{"key"}));
  EXPECT_NE(genex::hash_combine(1, 2), genex::hash_combine(2, 1));
}

TEST(GenexUmbrella, ExportsNewerAlgorithms) {
  auto vec = std::vector{3, 1, 2, 2};
  genex::nth_element(vec, vec.begin() + 1);
  genex::partial_sort(vec, vec.end());
  EXPECT_TRUE(genex::is_sorted(vec));
  EXPECT_TRUE(genex::starts_with(vec, std::vector{1, 2}));
  EXPECT_TRUE(genex::ends_with(vec, std::vector{2, 3}));
  EXPECT_EQ(genex::mismatch(vec, std::vector{1, 3}).in1, vec.begin() + 1);
  EXPECT_EQ(genex::adjacent_find(vec), vec.begin() + 1);
  EXPECT_EQ(genex::search(vec, std::vector{2, 3}).begin(), vec.begin() + 2);
  EXPECT_EQ(genex::equal_range(vec, 2).size(), 2uz);
  EXPECT_EQ(genex::minmax_element(vec).max, 3);
}
