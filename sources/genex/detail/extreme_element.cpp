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
  template <typename I, typename S, typename Comp, typename Proj>
  requires block_searchable_iters<I, S, Comp, Proj>
  constexpr auto extreme_element(I first, S last, Comp comp, Proj proj) -> I {
    using diff_t = iter_difference_t<I>;
    constexpr auto block = diff_t{256};

    auto best = meta::invoke(proj, *first);
    auto best_block = first;
    for (auto left = static_cast<diff_t>(last - first); left > 0;) {
      const auto count = std::min(left, block);
      auto block_best = best;
      for (auto i = diff_t{0}; i < count; ++i) {
        const auto value = meta::invoke(proj, first[i]);
        block_best = comp(value, block_best) ? value : block_best;
      }
      if (comp(block_best, best)) {
        best = block_best;
        best_block = first;
      }
      first += count;
      left -= count;
    }

    while (meta::invoke(proj, *best_block) != best) { ++best_block; }
    return best_block;
  }
}
