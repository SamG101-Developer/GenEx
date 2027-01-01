module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.is_sorted;
import genex.concepts;
import genex.detail.first_index;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I, typename S, typename Comp, typename Proj>
  concept order_checkable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_strict_weak_order<Comp, projected<I, Proj>>;

  template <typename Rng, typename Comp, typename Proj>
  concept order_checkable_range =
    forward_range<Rng> and
    order_checkable_iters<iterator_t<Rng>, sentinel_t<Rng>, Comp, Proj>;
}

namespace genex::algorithms::detail::impl {
  template <typename I, typename S, typename Comp, typename Proj>
  requires concepts::order_checkable_iters<I, S, Comp, Proj>
  constexpr auto do_is_sorted(
    I first, S last, Comp comp, Proj proj) -> bool {
    if (first == last) { return true; }
    for (auto next = first; ++next != last; first = next) {
      if (meta::invoke(comp, meta::invoke(proj, *next), meta::invoke(proj, *first))) { return false; }
    }
    return true;
  }

  template <typename I, typename S, typename Comp, typename Proj>
  requires concepts::order_checkable_iters<I, S, Comp, Proj>
    and genex::detail::block_comparable_iters<I, S, Comp, Proj>
  constexpr auto do_is_sorted(I first, S last, Comp comp, Proj) -> bool {
    const auto pairs = last - first - 1;
    return pairs <= 0 or pairs == genex::detail::first_index_by_block<iter_value_t<I>>(
      pairs, [&](const iter_difference_t<I> n) -> bool { return comp(first[n + 1], first[n]); });
  }
}

namespace genex {
  struct is_sorted_fn {
    template <
      typename I, typename S, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::order_checkable_iters<I, S, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, Comp comp = {}, Proj proj = {}) const -> bool {
      return algorithms::detail::impl::do_is_sorted(
        std::move(first), std::move(last),
        std::move(comp), std::move(proj));
    }

    /// Whether the range is already in order. "genex::sorted" makes a sorted
    /// copy instead.
    template <
      typename Rng, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::order_checkable_range<Rng, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Comp comp = {}, Proj proj = {}) const -> bool {
      auto [first, last] = iterators::iter_pair(rng);
      return algorithms::detail::impl::do_is_sorted(
        std::move(first), std::move(last),
        std::move(comp), std::move(proj));
    }
  };

  export inline constexpr is_sorted_fn is_sorted{};
}
