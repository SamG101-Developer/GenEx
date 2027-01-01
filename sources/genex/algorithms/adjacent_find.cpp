module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.adjacent_find;
import genex.concepts;
import genex.detail.first_index;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I, typename S, typename Pred, typename Proj>
  concept adjacent_findable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_binary_predicate<Pred, projected<I, Proj>, projected<I, Proj>>;

  template <typename Rng, typename Pred, typename Proj>
  concept adjacent_findable_range =
    forward_range<Rng> and
    adjacent_findable_iters<iterator_t<Rng>, sentinel_t<Rng>, Pred, Proj>;
}

namespace genex::algorithms::detail::impl {
  template <typename I, typename S, typename Pred, typename Proj>
  requires concepts::adjacent_findable_iters<I, S, Pred, Proj>
  constexpr auto do_adjacent_find(
    I first, S last, Pred pred, Proj proj) -> I {
    if (first == last) { return first; }
    for (auto next = first; ++next != last; first = next) {
      if (meta::invoke(pred, meta::invoke(proj, *first), meta::invoke(proj, *next))) { return first; }
    }
    return ++first;
  }

  template <typename I, typename S, typename Pred, typename Proj>
  requires concepts::adjacent_findable_iters<I, S, Pred, Proj>
    and genex::detail::block_comparable_iters<I, S, Pred, Proj>
  constexpr auto do_adjacent_find(I first, S last, Pred pred, Proj) -> I {
    const auto count = last - first;
    if (count == 0) { return first; }
    const auto i = genex::detail::first_index_by_block<iter_value_t<I>>(
      count - 1, [&](const iter_difference_t<I> n) -> bool { return pred(first[n], first[n + 1]); });
    return first + (i == count - 1 ? count : i);
  }
}

namespace genex {
  struct adjacent_find_fn {
    template <
      typename I, typename S, typename Pred = operations::eq,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::adjacent_findable_iters<I, S, Pred, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, Pred pred = {}, Proj proj = {}) const -> I {
      return algorithms::detail::impl::do_adjacent_find(
        std::move(first), std::move(last),
        std::move(pred), std::move(proj));
    }

    /// The first element that is equal to the one after it, or that "pred" is
    /// true for along with the one after it.
    template <
      typename Rng, typename Pred = operations::eq,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::adjacent_findable_range<Rng, Pred, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Pred pred = {}, Proj proj = {}) const -> borrowed_iterator_t<Rng> {
      auto [first, last] = iterators::iter_pair(rng);
      return algorithms::detail::impl::do_adjacent_find(
        std::move(first), std::move(last),
        std::move(pred), std::move(proj));
    }
  };

  export inline constexpr adjacent_find_fn adjacent_find{};
}
