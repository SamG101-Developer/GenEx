// Views that give one element for each of the source's, or leave some out.
#include "view_conformance.hpp"

import genex.views.address_of;
import genex.views.as_const;
import genex.views.cast_dynamic;
import genex.views.cast_static;
import genex.views.enumerate;
import genex.views.filter;
import genex.views.filter_map;
import genex.views.in;
import genex.views.indirect;
import genex.views.map;
import genex.views.move;
import genex.views.move_reverse;
import genex.views.ptr;
import genex.views.remove;
import genex.views.remove_if;
import genex.views.replace;
import genex.views.replace_if;
import genex.views.scan;
import genex.views.transform;
import genex.views.tuple_nth;
import genex.views.view;

using conformance::check_closure;
using conformance::make;
using conformance::number;
using conformance::of;
using conformance::piped;

namespace {
  constexpr auto needs_forward = conformance::rules{.input_source = false};

  constexpr auto is_even = [](const auto &x) { return number(x) % 2 == 0; };
  constexpr auto doubled = [](const auto &x) { return make<std::remove_cvref_t<decltype(x)>>(number(x) * 2); };
  constexpr auto by_reference = [](const auto &x) -> const auto& { return x; };
  constexpr auto doubled_if_even = [](const auto &x) {
    return is_even(x) ? std::optional(doubled(x)) : std::nullopt;
  };

  struct base {
    virtual ~base() = default;
  };

  struct derived final : base {
  };
}

CONFORMANCE_OF_EACH(AddressOf, {
  return check_closure(genex::views::address_of | genex::views::indirect, of<T>(1, 2, 3), of<T>(1, 2, 3));
})

CONFORMANCE_OF_EACH(AsConst, { return check_closure(genex::views::as_const, of<T>(1, 2, 3), of<T>(1, 2, 3)); })

CONFORMANCE_AT_RUNTIME(CastDynamic, {
  static auto a = derived();
  static auto b = base();
  return check_closure(
    genex::views::cast_dynamic<derived*>, std::vector<base*>{&a, &b, &a}, std::vector<derived*>{&a, &a});
})

CONFORMANCE(CastStatic, {
  return check_closure(genex::views::cast_static<long>, std::vector{1, 2, 3}, std::vector{1L, 2L, 3L});
})

CONFORMANCE_OF_EACH(Enumerate, {
  return check_closure(
    genex::views::enumerate, of<T>(5, 6, 7),
    std::vector<std::tuple<std::size_t, T>>{{0uz, make<T>(5)}, {1uz, make<T>(6)}, {2uz, make<T>(7)}});
})

CONFORMANCE_OF_EACH(Filter, { return check_closure(genex::views::filter(is_even), of<T>(1, 2, 3, 4, 6, 7), of<T>(2, 4, 6)); })

// This keeps an optional inside another one. Clang won't destroy Microsoft's in a constant expression when it holds a
// string, though MSVC will, and so will Clang with the other standard libraries.
#if defined(_MSC_VER) and defined(__clang__)
#define CONFORMANCE_OF_FILTER_MAP CONFORMANCE_OF_EACH_AT_RUNTIME
#else
#define CONFORMANCE_OF_FILTER_MAP CONFORMANCE_OF_EACH
#endif

CONFORMANCE_OF_FILTER_MAP(FilterMap, {
  return check_closure(genex::views::filter_map(doubled_if_even), of<T>(1, 2, 3, 4), of<T>(4, 8));
})

CONFORMANCE_OF_EACH(In, {
  const auto other = of<T>(2, 4);
  return conformance::first_failure({
    check_closure(genex::views::in(other), of<T>(1, 2, 3, 4), of<T>(2, 4)),
    check_closure(genex::views::in(of<T>(2, 4)), of<T>(1, 2, 3, 4), of<T>(2, 4))});
})

CONFORMANCE_OF_EACH(NotIn, {
  const auto other = of<T>(2, 4);
  return conformance::first_failure({
    check_closure(genex::views::not_in(other), of<T>(1, 2, 3, 4), of<T>(1, 3)),
    check_closure(genex::views::not_in(of<T>(2, 4)), of<T>(1, 2, 3, 4), of<T>(1, 3))});
})

CONFORMANCE_AT_RUNTIME(Indirect, {
  const auto pointers = std::vector{std::make_shared<int>(1), std::make_shared<int>(2)};
  return check_closure(genex::views::indirect, pointers, std::vector{1, 2});
})

CONFORMANCE_AT_RUNTIME(Ptr, {
  const auto pointers = std::vector{std::make_shared<int>(1), std::make_shared<int>(2)};
  return check_closure(genex::views::ptr, pointers, std::vector{pointers[0].get(), pointers[1].get()});
})

CONFORMANCE_OF_EACH(Keys, {
  const auto pairs = std::vector<std::pair<T, int>>{{make<T>(1), 5}, {make<T>(2), 6}};
  return check_closure(genex::views::keys, pairs, of<T>(1, 2));
})

CONFORMANCE_OF_EACH(Vals, {
  const auto pairs = std::vector<std::pair<int, T>>{{5, make<T>(1)}, {6, make<T>(2)}};
  return check_closure(genex::views::vals, pairs, of<T>(1, 2));
})

CONFORMANCE_OF_EACH(Move, { return check_closure(genex::views::move, of<T>(1, 2, 3), of<T>(1, 2, 3)); })

CONFORMANCE_OF_EACH(MoveReverse, { return check_closure<needs_forward>(genex::views::move_reverse, of<T>(1, 2, 3), of<T>(3, 2, 1)); })

CONFORMANCE_OF_EACH(Remove, {
  const auto remove = piped([](auto &&rng) { return genex::views::remove(rng, make<T>(2)); });
  return check_closure(remove, of<T>(1, 2, 3, 2), of<T>(1, 3));
})

CONFORMANCE_OF_EACH(RemoveIf, { return check_closure(genex::views::remove_if(is_even), of<T>(1, 2, 3, 4), of<T>(1, 3)); })

CONFORMANCE_OF_EACH(Replace, {
  const auto replace = piped([](auto &&rng) { return genex::views::replace(rng, make<T>(2), make<T>(9)); });
  return check_closure(replace, of<T>(1, 2, 3, 2), of<T>(1, 9, 3, 9));
})

CONFORMANCE_OF_EACH(ReplaceIf, {
  return check_closure(genex::views::replace_if(is_even, make<T>(9)), of<T>(1, 2, 3, 4), of<T>(1, 9, 3, 9));
})

CONFORMANCE_OF_EACH(Reverse, { return check_closure<needs_forward>(genex::views::reverse, of<T>(1, 2, 3), of<T>(3, 2, 1)); })

CONFORMANCE(Scan, { return check_closure(genex::views::scan(10), std::vector{1, 2, 3}, std::vector{11, 13, 16}); })

CONFORMANCE_OF_EACH(PartialSum, {
  const auto a = make<T>(1);
  const auto b = make<T>(2);
  return check_closure(genex::views::partial_sum, std::vector{a, b, b}, std::vector<T>{a, a + b, a + b + b});
})

CONFORMANCE_OF_EACH(Transform, { return check_closure(genex::views::transform(doubled), of<T>(1, 2, 3), of<T>(2, 4, 6)); })

CONFORMANCE_OF_EACH(TransformByReference, {
  return check_closure(genex::views::transform(by_reference), of<T>(1, 2, 3), of<T>(1, 2, 3));
})

CONFORMANCE_OF_EACH(TransformCapturing, {
  const auto add = make<int>(1);
  return check_closure(
    genex::views::transform([add](const T &x) { return make<T>(number(x) + add); }), of<T>(1, 2, 3), of<T>(2, 3, 4));
})

CONFORMANCE_OF_EACH(TupleNth, {
  const auto tuples = std::vector<std::tuple<int, T>>{{5, make<T>(1)}, {6, make<T>(2)}};
  return check_closure(genex::views::tuple_nth<1>, tuples, of<T>(1, 2));
})

CONFORMANCE_OF_EACH(View, { return check_closure(genex::views::view, of<T>(1, 2, 3), of<T>(1, 2, 3)); })
