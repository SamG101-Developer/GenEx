module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.nth_element;
import genex.concepts;
import genex.detail.projected_less;
import genex.detail.select_impl;
import genex.iterators.access;
import genex.iterators.next;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I, typename S, typename Comp, typename Proj>
  concept nth_selectable_iters =
    std::random_access_iterator<I> and
    std::sentinel_for<S, I> and
    sortable<I, Comp, Proj>;

  template <typename Rng, typename Comp, typename Proj>
  concept nth_selectable_range =
    random_access_range<Rng> and
    nth_selectable_iters<iterator_t<Rng>, sentinel_t<Rng>, Comp, Proj>;
}

namespace genex {
  struct nth_element_fn {
    template <
      typename I, typename S, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::nth_selectable_iters<I, S, Comp, Proj>
    GENEX_INLINE constexpr auto operator()(
      I first, I nth, S last, Comp comp = {}, Proj proj = {}) const -> I {
      auto end = iterators::next(nth, std::move(last));
      auto less = genex::detail::projected_less<Comp, Proj>{comp, proj};
      algorithms::detail::select_any(std::move(first), std::move(nth), end, less);
      return end;
    }

    /// Puts the element that sorting would put at "nth" there, with none after it
    /// that are lower, and none before it that are higher. Returns the end.
    template <
      typename Rng, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::nth_selectable_range<Rng, Comp, Proj>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, iterator_t<Rng> nth, Comp comp = {},
      Proj proj = {}) const -> borrowed_iterator_t<Rng> {
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);
      return (*this)(
        std::move(first), std::move(nth), std::move(last),
        std::move(comp), std::move(proj));
    }
  };

  export inline constexpr nth_element_fn nth_element{};
}
