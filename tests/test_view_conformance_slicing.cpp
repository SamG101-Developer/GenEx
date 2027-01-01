// Views that give part of the source, or cut it up.
#include "view_conformance.hpp"

import genex.views.chunk;
import genex.views.chunk_by;
import genex.views.cycle;
import genex.views.divide;
import genex.views.drop;
import genex.views.drop_last;
import genex.views.drop_while;
import genex.views.duplicates;
import genex.views.empty;
import genex.views.generate;
import genex.views.iota;
import genex.views.materialize;
import genex.views.pairwise;
import genex.views.repeat;
import genex.views.single;
import genex.views.slice;
import genex.views.slide;
import genex.views.split;
import genex.views.stride;
import genex.views.take;
import genex.views.take_last;
import genex.views.take_while;
import genex.views.unique;

using conformance::check_closure;
using conformance::check_view;
using conformance::make;
using conformance::number;
using conformance::of;

namespace {
  constexpr auto needs_forward = conformance::rules{.input_source = false};

  constexpr auto is_small = [](const auto &x) { return number(x) < 3; };
  constexpr auto same_parity = [](const auto &a, const auto &b) { return number(a) % 2 == number(b) % 2; };

  template <typename T>
  using nested = std::vector<std::vector<T>>;
}

CONFORMANCE_OF_EACH(Chunk, {
  return check_closure<needs_forward>(
    genex::views::chunk(2), of<T>(1, 2, 3, 4, 5), nested<T>{of<T>(1, 2), of<T>(3, 4), of<T>(5)});
})

CONFORMANCE_OF_EACH(ChunkBy, {
  return check_closure<needs_forward>(
    genex::views::chunk_by(same_parity), of<T>(1, 3, 2, 5), nested<T>{of<T>(1, 3), of<T>(2), of<T>(5)});
})

CONFORMANCE_OF_EACH(Cycle, {
  return check_closure<conformance::rules{.input_source = false, .shortest = 1}>(
    genex::views::cycle | genex::views::take(7), of<T>(1, 2, 3), of<T>(1, 2, 3, 1, 2, 3, 1));
})

// This gives an array of views, or of vectors for an rvalue, so each is checked by itself.
CONFORMANCE_OF_EACH(Divide, {
  const auto check = [](auto &&parts) {
    return conformance::first_failure({
      conformance::check_reads(parts[0], of<T>(1, 2)),
      conformance::check_reads(parts[1], of<T>(3))});
  };
  auto source = of<T>(1, 2, 3);
  return conformance::first_failure({
    check(source | genex::views::divide<2>),
    check(std::as_const(source) | genex::views::divide<2>),
    check(of<T>(1, 2, 3) | genex::views::divide<2>)});
})

CONFORMANCE_OF_EACH(Drop, { return check_closure(genex::views::drop(2), of<T>(1, 2, 3, 4), of<T>(3, 4)); })

CONFORMANCE_OF_EACH(DropLast, { return check_closure(genex::views::drop_last(2), of<T>(1, 2, 3, 4), of<T>(1, 2)); })

CONFORMANCE_OF_EACH(DropWhile, {
  return check_closure(genex::views::drop_while(is_small), of<T>(1, 2, 3, 1), of<T>(3, 1));
})

CONFORMANCE_OF_EACH(Duplicates, { return check_closure<needs_forward>(genex::views::duplicates, of<T>(1, 2, 3, 1), of<T>(1, 1)); })

CONFORMANCE_OF_EACH(Materialize, {
  return check_closure(genex::views::materialize | genex::views::reverse, of<T>(1, 2, 3), of<T>(3, 2, 1));
})

CONFORMANCE_OF_EACH(Pairwise, {
  return check_closure<needs_forward>(
    genex::views::pairwise, of<T>(1, 2, 3),
    std::vector<std::tuple<T, T>>{{make<T>(1), make<T>(2)}, {make<T>(2), make<T>(3)}});
})

CONFORMANCE_OF_EACH(Slice, { return check_closure(genex::views::slice(1, 3), of<T>(1, 2, 3, 4), of<T>(2, 3)); })

CONFORMANCE_OF_EACH(Slide, {
  return check_closure<needs_forward>(genex::views::slide(2), of<T>(1, 2, 3, 4), nested<T>{of<T>(1, 2), of<T>(2, 3), of<T>(3, 4)});
})

CONFORMANCE_OF_EACH(Split, {
  return check_closure<needs_forward>(
    genex::views::split(make<T>(0)), of<T>(1, 2, 0, 3, 0, 4), nested<T>{of<T>(1, 2), of<T>(3), of<T>(4)});
})

CONFORMANCE_OF_EACH(Stride, { return check_closure<needs_forward>(genex::views::stride(2), of<T>(1, 2, 3, 4, 5), of<T>(1, 3, 5)); })

CONFORMANCE_OF_EACH(Take, { return check_closure(genex::views::take(2), of<T>(1, 2, 3, 4), of<T>(1, 2)); })

CONFORMANCE_OF_EACH(TakeLast, { return check_closure(genex::views::take_last(2), of<T>(1, 2, 3, 4), of<T>(3, 4)); })

CONFORMANCE_OF_EACH(TakeWhile, {
  return check_closure(genex::views::take_while(is_small), of<T>(1, 2, 3, 1), of<T>(1, 2));
})

CONFORMANCE_OF_EACH(Unique, { return check_closure<needs_forward>(genex::views::unique, of<T>(1, 1, 2, 2, 1), of<T>(1, 2, 1)); })

// These aren't made from a range.
CONFORMANCE_OF_EACH(Empty, { return check_view(genex::views::empty<T>, std::vector<T>()); })

CONFORMANCE_OF_EACH(GenerateN, {
  return check_view(genex::views::generate_n([next = 0]() mutable { return make<T>(next++); }, 3), of<T>(0, 1, 2));
})

CONFORMANCE(Iota, {
  return conformance::first_failure({
    check_view(genex::views::iota(1, 4), std::vector{1, 2, 3}),
    check_view(genex::views::iota(-1, 6, 3), std::vector{-1, 2, 5}),
    check_view(genex::views::iota(2, 2), std::vector<int>())});
})

CONFORMANCE_OF_EACH(Repeat, { return check_view(genex::views::repeat(make<T>(7), 3), of<T>(7, 7, 7)); })

CONFORMANCE_OF_EACH(Single, { return check_view(genex::views::single(make<T>(7)), of<T>(7)); })
