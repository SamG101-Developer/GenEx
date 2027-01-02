#include <concepts>
#include <cstddef>
#include <gtest/gtest.h>
#include <set>
#include <list>
#include <forward_list>
#include <memory>
#include <utility>
#include <vector>

import genex.to_container;
import genex.views.enumerate;
import genex.views.reverse;
import genex.views.transform;

TEST(GenexViewsEnumerate, VecInput) {
  auto vec1 = std::vector{8, 9};

  const auto rng = vec1
    | genex::views::enumerate
    | genex::to<std::vector>();
  EXPECT_EQ(rng[0].first, 0);
  EXPECT_EQ(rng[0].second, 8);
  EXPECT_EQ(rng[1].first, 1);
  EXPECT_EQ(rng[1].second, 9);
}

// Each element is the underlying iterator's reference, as "std::views::enumerate" gives it: an element of a container
// is referred to, not copied.
TEST(GenexViewsEnumerate, ElementIsReferred) {
  auto vec = std::vector{8, 9};
  auto rng = vec | genex::views::enumerate;
  static_assert(std::same_as<decltype(*rng.begin()), std::pair<std::size_t, int&>>);

  for (auto [i, x] : rng) { x = static_cast<int>(i) * 10; }
  EXPECT_EQ(vec, (std::vector{0, 10}));
}

TEST(GenexViewsEnumerate, ConstElementIsReferred) {
  const auto vec = std::vector{8, 9};
  auto rng = vec | genex::views::enumerate;
  static_assert(std::same_as<decltype(*rng.begin()), std::pair<std::size_t, int const&>>);
  EXPECT_EQ(&(*rng.begin()).second, &vec[0]);
}

// A move-only element enumerates, as nothing is copied.
TEST(GenexViewsEnumerate, MoveOnlyInput) {
  auto vec = std::vector<std::unique_ptr<int>>();
  vec.emplace_back(std::make_unique<int>(8));
  vec.emplace_back(std::make_unique<int>(9));

  auto sum = 0uz;
  for (auto const &[i, p] : vec | genex::views::enumerate) {
    EXPECT_EQ(p.get(), vec[i].get());
    sum += i * static_cast<std::size_t>(*p);
  }
  EXPECT_EQ(sum, 9uz);
}

// A view yielding values still yields pairs of values.
TEST(GenexViewsEnumerate, ValueInput) {
  const auto vec = std::vector{8, 9};
  auto rng = vec
    | genex::views::transform([](int x) { return x + 1; })
    | genex::views::enumerate;
  static_assert(std::same_as<decltype(*rng.begin()), std::pair<std::size_t, int>>);

  const auto out = rng | genex::to<std::vector>();
  EXPECT_EQ(out[0].second, 9);
  EXPECT_EQ(out[1].second, 10);
}

// A list's iterators can't say how many elements there are, but the list can.
TEST(GenexViewsEnumerate, ReversedList) {
  auto list = std::list<std::string>{"a", "b", "c"};
  const auto exp = std::vector<std::pair<std::size_t, std::string>>{{2, "c"}, {1, "b"}, {0, "a"}};
  const auto reversed = genex::views::enumerate | genex::views::reverse;
  EXPECT_EQ(list | reversed | genex::to<std::vector>(), exp);
  EXPECT_EQ(std::as_const(list) | reversed | genex::to<std::vector>(), exp);
  EXPECT_EQ(std::list(list) | reversed | genex::to<std::vector>(), exp);

  for (auto [i, x] : list | reversed) { x += std::to_string(i); }
  EXPECT_EQ(list, (std::list<std::string>{"a0", "b1", "c2"}));

  list.clear();
  EXPECT_TRUE((list | reversed | genex::to<std::vector>()).empty());
}

TEST(GenexViewsEnumerate, ReversedSet) {
  const auto set = std::set{7, 8, 9};
  const auto exp = std::vector<std::pair<std::size_t, int>>{{2, 9}, {1, 8}, {0, 7}};
  EXPECT_EQ(set | genex::views::enumerate | genex::views::reverse | genex::to<std::vector>(), exp);
}

// Without a count, the indices would be wrong, so these shouldn't compile.
namespace {
  template <typename Rng>
  concept enumerates = requires(Rng &rng) { rng | genex::views::enumerate; };

  template <typename Rng>
  concept enumerates_backwards = requires(Rng &rng) { rng | genex::views::enumerate | genex::views::reverse; };

  using transformed_list = decltype(std::declval<std::list<int>&>() | genex::views::transform(std::negate{}));
  using owned_list = decltype(std::list<int>() | genex::views::transform(std::negate{}));
  static_assert(enumerates<transformed_list> and not enumerates_backwards<transformed_list>);
  static_assert(enumerates<owned_list> and not enumerates_backwards<owned_list>);
  static_assert(enumerates<std::forward_list<int>> and not enumerates_backwards<std::forward_list<int>>);
}
