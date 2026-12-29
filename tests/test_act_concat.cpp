#include <gtest/gtest.h>
#include <cstddef>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

import genex.actions.concat;
import genex.views.filter;
import genex.views.take;
import genex.views.transform;

TEST(GenexActionsConcat, VecTwo) {
  auto vec1 = std::vector{0, 1, 2, 3, 4};
  auto vec2 = std::vector{5, 6, 7, 8, 9};
  vec1 |= genex::actions::concat(vec2);
  const auto exp = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  EXPECT_EQ(vec1, exp);
}

TEST(GenexActionsConcat, VecThree) {
  auto vec1 = std::vector{0, 1, 2};
  auto vec2 = std::vector{3, 4, 5};
  auto vec3 = std::vector{6, 7, 8, 9};
  vec1 |= genex::actions::concat(vec2);
  vec1 |= genex::actions::concat(vec3);
  const auto exp = std::vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  EXPECT_EQ(vec1, exp);
}

TEST(GenexActionsConcat, IntoASet) {
  auto set = std::set{1, 2};
  auto vec = std::vector{3, 2, 4};
  set |= genex::actions::concat(vec);
  EXPECT_EQ(set, (std::set{1, 2, 3, 4}));
  EXPECT_EQ(vec, (std::vector{3, 2, 4}));
}

TEST(GenexActionsConcat, IntoASetFromAnRvalue) {
  auto set = std::set<std::string>{"a"};
  set |= genex::actions::concat(std::vector<std::string>{"b", "a"});
  EXPECT_EQ(set, (std::set<std::string>{"a", "b"}));
}

TEST(GenexActionsConcat, IntoASetFromALazyRange) {
  auto set = std::set{1};
  auto vec = std::vector{2, 3, 4};
  set |= genex::actions::concat(vec | genex::views::filter([](const int x) { return x % 2 == 0; }));
  EXPECT_EQ(set, (std::set{1, 2, 4}));
}

TEST(GenexActionsConcat, IntoOtherAssociativeContainers) {
  auto vec = std::vector{1, 1, 2};

  auto multiset = std::multiset{1};
  multiset |= genex::actions::concat(vec);
  EXPECT_EQ(multiset, (std::multiset{1, 1, 1, 2}));

  auto unordered = std::unordered_set{1};
  unordered |= genex::actions::concat(vec);
  EXPECT_EQ(unordered, (std::unordered_set{1, 2}));

  auto map = std::map<int, std::string>{{1, "a"}};
  auto pairs = std::vector<std::pair<int, std::string>>{{1, "ignored"}, {2, "b"}};
  map |= genex::actions::concat(pairs);
  EXPECT_EQ(map, (std::map<int, std::string>{{1, "a"}, {2, "b"}}));
}

TEST(GenexActionsConcat, FromASetIntoAVector) {
  auto vec = std::vector{9};
  const auto set = std::set{1, 2};
  vec |= genex::actions::concat(set);
  EXPECT_EQ(vec, (std::vector{9, 1, 2}));
}

TEST(GenexActionsConcat, SeveralAtOnceIntoASet) {
  auto set = std::set{1};
  auto vec = std::vector{2};
  auto list = std::list{3};
  static_cast<void>(genex::actions::concat(set, vec, list));
  EXPECT_EQ(set, (std::set{1, 2, 3}));
}

TEST(GenexActionsConcat, MovesElementsOutOfAnRvalue) {
  auto list = std::list<std::unique_ptr<int>>();
  auto source = std::vector<std::unique_ptr<int>>();
  source.push_back(std::make_unique<int>(1));
  static_cast<void>(genex::actions::concat(list, std::move(source)));
  ASSERT_EQ(list.size(), 1uz);
  EXPECT_EQ(*list.front(), 1);
}

namespace {
  template <typename Rng1, typename Rng2>
  concept has_range_insert = requires(Rng1 &rng1, Rng2 &rng2) {
    rng1.insert(rng1.end(), rng2.begin(), rng2.end());
  };
}

// The associative containers have no way to insert a range at a position, which is what sends them one at a time.
static_assert(has_range_insert<std::vector<int>, std::vector<int>>);
static_assert(has_range_insert<std::list<int>, std::vector<int>>);
static_assert(not has_range_insert<std::set<int>, std::vector<int>>);
static_assert(not has_range_insert<std::map<int, int>, std::vector<std::pair<int, int>>>);

namespace {
  constexpr auto twice = [](const int x) { return x * 2; };

  auto allocations = 0;

  template <typename T>
  struct counting_allocator {
    using value_type = T;

    counting_allocator() = default;
    template <typename U>
    counting_allocator(const counting_allocator<U>&) {}

    auto allocate(const std::size_t n) -> T* { ++allocations; return std::allocator<T>().allocate(n); }
    auto deallocate(T *p, const std::size_t n) -> void { std::allocator<T>().deallocate(p, n); }
    auto operator==(const counting_allocator&) const -> bool = default;
  };

  using counted_vec = std::vector<int, counting_allocator<int>>;
}

TEST(GenexActionsConcat, SeveralAtOnceAllocateOnce) {
  auto vec = counted_vec{0};
  auto rhs1 = std::vector<int>(100, 1);
  auto rhs2 = std::list<int>(100, 2);
  auto rhs3 = std::vector<int>(100, 3);
  allocations = 0;
  static_cast<void>(genex::actions::concat(vec, rhs1, rhs2, rhs3));
  EXPECT_EQ(allocations, 1);
  ASSERT_EQ(vec.size(), 301uz);
  EXPECT_EQ(vec[0], 0);
  EXPECT_EQ(vec[1], 1);
  EXPECT_EQ(vec[101], 2);
  EXPECT_EQ(vec[300], 3);
}

TEST(GenexActionsConcat, FromASizedLazyRange) {
  auto vec = counted_vec{9};
  auto rhs = std::vector<int>(100, 1);
  allocations = 0;
  vec |= genex::actions::concat(rhs | genex::views::transform(twice));
  EXPECT_EQ(allocations, 1);
  ASSERT_EQ(vec.size(), 101uz);
  EXPECT_EQ(vec.front(), 9);
  EXPECT_EQ(vec.back(), 2);
}

// Making only just enough room each time would move everything each time.
TEST(GenexActionsConcat, RepeatedlyGrowsGeometrically) {
  auto vec = std::vector<int>();
  auto one = std::vector{1};
  auto two = std::vector{2};
  auto moves = 0;
  for (auto i = 0; i < 1000; ++i) {
    const auto capacity = vec.capacity();
    vec |= genex::actions::concat(one | genex::views::transform(twice));
    static_cast<void>(genex::actions::concat(vec, one, two));
    if (vec.capacity() != capacity) { ++moves; }
  }
  EXPECT_EQ(vec.size(), 3000uz);
  EXPECT_LT(moves, 20);
}

TEST(GenexActionsConcat, SeveralAtOnceIntoAString) {
  auto str = std::string("a");
  auto rhs = std::string("b");
  static_cast<void>(genex::actions::concat(str, rhs, std::vector{'c', 'd'}));
  EXPECT_EQ(str, "abcd");
}

TEST(GenexActionsConcat, LazyRangesOfEveryStrength) {
  const auto exp = std::vector{9, 2, 4, 6};
  auto vec = std::vector{1, 2, 3};
  auto list = std::list{1, 2, 3};
  const auto check = [&](auto &&rng) {
    auto out = std::vector{9};
    out |= genex::actions::concat(rng);
    EXPECT_EQ(out, exp);
    auto out_list = std::list{9};
    out_list |= genex::actions::concat(rng);
    EXPECT_EQ(out_list, std::list<int>(exp.begin(), exp.end()));
  };
  check(vec | genex::views::transform(twice));
  check(list | genex::views::transform(twice));
  check(list | genex::views::transform(twice) | genex::views::take(3));
  check(vec | genex::views::filter([](int) { return true; }) | genex::views::transform(twice));

  auto str = std::string("a");
  str |= genex::actions::concat(std::string("bc") | genex::views::transform([](const char c) { return static_cast<char>(c + 1); }));
  EXPECT_EQ(str, "acd");
}
