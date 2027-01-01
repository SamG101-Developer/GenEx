// Views over several ranges, or a range of them. Those taking another range are given both an lvalue, which they refer
// to, and an rvalue, which they have to keep.
#include "view_conformance.hpp"

import genex.views.cartesian_product;
import genex.views.concat;
import genex.views.flat_map;
import genex.views.interleave;
import genex.views.intersperse;
import genex.views.join;
import genex.views.join_with;
import genex.views.set_algorithms;
import genex.views.zip;
import genex.views.zip_with;

using conformance::check_closure;
using conformance::check_view;
using conformance::first_failure;
using conformance::make;
using conformance::number;
using conformance::of;
using conformance::piped;

namespace {
  constexpr auto needs_forward = conformance::rules{.input_source = false};

  template <typename T>
  using nested = std::vector<std::vector<T>>;

  template <typename T>
  constexpr auto pair_up(const int a, const int b) -> std::tuple<T, T> { return {make<T>(a), make<T>(b)}; }

  // Checks a closure that's given another range, both ways that it can be.
  template <typename T, typename Value>
  constexpr auto check_both(
    auto closure, const std::vector<T> &source, const std::vector<T> &other, const std::vector<Value> &exp) {
    return first_failure({
      check_closure(closure(other), source, exp),
      check_closure(closure(std::vector<T>(other)), source, exp)});
  }
}

#define GIVEN_ANOTHER(View) [](auto &&other) { return View(std::forward<decltype(other)>(other)); }

CONFORMANCE_OF_EACH(CartesianProduct, {
  return check_both(
    GIVEN_ANOTHER(genex::views::cartesian_product), of<T>(1, 2), of<T>(3, 4),
    std::vector{pair_up<T>(1, 3), pair_up<T>(1, 4), pair_up<T>(2, 3), pair_up<T>(2, 4)});
})

CONFORMANCE_OF_EACH(Concat, {
  const auto other = of<T>(3, 4);
  const auto concat = piped([&other](auto &&rng) { return genex::views::concat(rng, other); });
  return check_closure(concat, of<T>(1, 2), of<T>(1, 2, 3, 4));
})

CONFORMANCE_OF_EACH(ConcatSeveral, {
  const auto none = of<T>();
  const auto other = of<T>(3);
  const auto concat = piped([&](auto &&rng) { return genex::views::concat(none, rng, none, other, rng); });
  return check_closure(concat, of<T>(1, 2), of<T>(1, 2, 3, 1, 2));
})

// The ranges that it makes are kept in a "shared_ptr", which not every standard library has as "constexpr".
CONFORMANCE_OF_EACH_AT_RUNTIME(FlatMap, {
  const auto twice = [](const T &x) { return std::vector<T>(2, x); };
  return check_closure(genex::views::flat_map(twice), of<T>(1, 2, 3), of<T>(1, 1, 2, 2, 3, 3));
})

CONFORMANCE_OF_EACH(Interleave, {
  return check_both(
    GIVEN_ANOTHER(genex::views::interleave), of<T>(1, 2, 3), of<T>(7, 8), of<T>(1, 7, 2, 8, 3));
})

CONFORMANCE_OF_EACH(Intersperse, {
  return check_closure<needs_forward>(genex::views::intersperse(make<T>(0)), of<T>(1, 2, 3), of<T>(1, 0, 2, 0, 3));
})

CONFORMANCE_OF_EACH(Join, {
  return check_closure(
    genex::views::join, nested<T>{of<T>(1, 2), of<T>(), of<T>(3), of<T>()}, of<T>(1, 2, 3));
})

CONFORMANCE_OF_EACH(JoinWith, {
  return check_closure<needs_forward>(
    genex::views::join_with(make<T>(0)), nested<T>{of<T>(1, 2), of<T>(), of<T>(3)}, of<T>(1, 2, 0, 3));
})

CONFORMANCE_OF_EACH(SetUnion, {
  return check_both(
    GIVEN_ANOTHER(genex::views::set_union), of<T>(1, 2, 4), of<T>(2, 3, 5), of<T>(1, 2, 3, 4, 5));
})

CONFORMANCE_OF_EACH(SetIntersection, {
  return check_both(GIVEN_ANOTHER(genex::views::set_intersection), of<T>(1, 2, 4), of<T>(2, 3, 4), of<T>(2, 4));
})

CONFORMANCE_OF_EACH(SetDifference, {
  return check_both(GIVEN_ANOTHER(genex::views::set_difference), of<T>(1, 2, 4), of<T>(2, 3), of<T>(1, 4));
})

CONFORMANCE_OF_EACH(SetSymmetricDifference, {
  return check_both(
    GIVEN_ANOTHER(genex::views::set_symmetric_difference), of<T>(1, 2, 4), of<T>(2, 3), of<T>(1, 3, 4));
})

CONFORMANCE_OF_EACH(Zip, {
  return check_both(
    GIVEN_ANOTHER(genex::views::zip), of<T>(1, 2, 3), of<T>(4, 5, 6),
    std::vector{pair_up<T>(1, 4), pair_up<T>(2, 5), pair_up<T>(3, 6)});
})

CONFORMANCE_OF_EACH(ZipWith, {
  const auto add = [](const T &a, const T &b) { return make<T>(number(a) + number(b)); };
  return check_both(
    [add](auto &&other) { return genex::views::zip_with(std::forward<decltype(other)>(other), add); },
    of<T>(1, 2, 3), of<T>(4, 5, 6), of<T>(5, 7, 9));
})
