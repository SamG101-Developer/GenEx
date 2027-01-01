module;
#include <genex/detail/macros.hpp>

export module genex.detail.extreme_element;
import genex.concepts;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail {
  template <typename Proj>
  concept block_projection =
    std::same_as<Proj, meta::identity> or
    std::is_member_object_pointer_v<Proj>;

  template <typename Comp>
  concept block_comparison =
    std::same_as<Comp, operations::lt> or
    std::same_as<Comp, operations::gt>;

  /// Integers small enough that x86 can compare a vector of them without any
  /// extensions. Floats aren't here as the order that they're compared in can
  /// change the result, so the compiler has to keep to it.
  template <typename T>
  concept block_value = std::integral<T> and sizeof(T) <= 4;

  /// Whether the best value can be found with vector instructions, separately
  /// from where it is.
  template <typename I, typename S, typename Comp, typename Proj>
  concept block_searchable_iters =
    std::contiguous_iterator<I> and
    std::sized_sentinel_for<S, I> and
    block_comparison<Comp> and
    block_projection<Proj> and
    not std::is_volatile_v<std::remove_reference_t<iter_reference_t<I>>> and
    block_value<std::remove_cvref_t<
      std::invoke_result_t<Proj&, iter_reference_t<I>>>>;
}

export namespace genex::algorithms::detail {
  /// Finds the first element that no other is better than, which is what
  /// "comp(a, b)" says of "a". The range can't be empty.
  template <typename I, typename S, typename Comp, typename Proj>
  constexpr auto extreme_element(I first, S last, Comp comp, Proj proj) -> I {
    for (auto next = first; ++next != last;) {
      if (meta::invoke(comp, meta::invoke(proj, *next), meta::invoke(proj, *first))) { first = next; }
    }
    return first;
  }

  /// Keeping track of the position stops a loop from being vectorized. This only
  /// tracks which block the best value was in, and looks for it there at the end.
  /// Each block is split into lanes with a best value each, as with only one, every
  /// comparison would have to wait for the last. Members of a struct are spread out,
  /// which GCC can't vectorize in lanes, so they do only have one.
  template <typename I, typename S, typename Comp, typename Proj>
  requires block_searchable_iters<I, S, Comp, Proj>
  constexpr auto extreme_element(I first, S last, Comp comp, Proj proj) -> I {
    using diff_t = iter_difference_t<I>;
    using value_t = std::remove_cvref_t<std::invoke_result_t<Proj&, iter_reference_t<I>>>;
    constexpr auto block = diff_t{256};
    constexpr auto lanes = diff_t{64 / sizeof(value_t)};
    const auto better_of = [&](const value_t a, const value_t b) -> value_t { return comp(a, b) ? a : b; };

    value_t best = meta::invoke(proj, *first);
    auto best_block = first;
    for (auto left = static_cast<diff_t>(last - first); left > 0;) {
      const auto count = std::min(left, block);
      auto block_best = best;
      auto i = diff_t{0};
      if (std::same_as<Proj, meta::identity> and count >= lanes) {
        value_t lane_best GENEX_INDETERMINATE[lanes];
        for (auto lane = diff_t{0}; lane < lanes; ++lane) { lane_best[lane] = meta::invoke(proj, first[lane]); }
        for (i = lanes; i + lanes <= count; i += lanes) {
          for (auto lane = diff_t{0}; lane < lanes; ++lane) {
            lane_best[lane] = better_of(meta::invoke(proj, first[i + lane]), lane_best[lane]);
          }
        }
        for (const auto value : lane_best) { block_best = better_of(value, block_best); }
      }
      for (; i < count; ++i) { block_best = better_of(meta::invoke(proj, first[i]), block_best); }

      if (comp(block_best, best)) {
        best = block_best;
        best_block = first;
      }
      first += count;
      left -= count;
    }

    // Keep this to one simple loop: GCC then leaves it out if only the value of
    // the element is used, and not where it is.
    while (meta::invoke(proj, *best_block) != best) { ++best_block; }
    return best_block;
  }

  /// Finds the first element that no other is before, and the first that no other
  /// is after, in one pass. The range can't be empty. Taking two elements at a time
  /// and comparing them to each other first means that only one of them could be the
  /// lowest and only the other the highest, so it's three comparisons and not four.
  template <typename I, typename S, typename Comp, typename Proj>
  constexpr auto extreme_elements(I first, S last, Comp comp, Proj proj) -> std::pair<I, I> {
    const auto before = [&](const I &a, const I &b) -> bool {
      return meta::invoke(comp, meta::invoke(proj, *a), meta::invoke(proj, *b));
    };

    auto lowest = first;
    auto highest = first;
    while (++first != last) {
      auto next = first;
      if (++next == last) {
        if (before(first, lowest)) { lowest = first; }
        else if (before(highest, first)) { highest = first; }
        break;
      }

      if (before(next, first)) {
        if (before(next, lowest)) { lowest = next; }
        if (before(highest, first)) { highest = first; }
      }
      else {
        if (before(first, lowest)) { lowest = first; }
        // The two can be equal, and then it's the first of them that's wanted.
        if (before(highest, next)) { highest = before(first, next) ? next : first; }
      }
      first = std::move(next);
    }
    return {std::move(lowest), std::move(highest)};
  }

  /// Two vectorized passes are faster than one that isn't.
  template <typename I, typename S, typename Comp, typename Proj>
  requires block_searchable_iters<I, S, Comp, Proj>
  constexpr auto extreme_elements(I first, S last, Comp comp, Proj proj) -> std::pair<I, I> {
    using flipped_t = std::conditional_t<
      std::same_as<Comp, operations::lt>, operations::gt, operations::lt>;
    return {extreme_element(first, last, comp, proj), extreme_element(first, last, flipped_t{}, proj)};
  }
}
