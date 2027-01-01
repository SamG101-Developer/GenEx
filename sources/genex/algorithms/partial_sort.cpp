module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.partial_sort;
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
  concept partially_sortable_iters =
    std::random_access_iterator<I> and
    std::sentinel_for<S, I> and
    sortable<I, Comp, Proj>;

  template <typename Rng, typename Comp, typename Proj>
  concept partially_sortable_range =
    random_access_range<Rng> and
    partially_sortable_iters<iterator_t<Rng>, sentinel_t<Rng>, Comp, Proj>;
}

namespace genex {
  struct partial_sort_fn {
    template <
      typename I, typename S, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::partially_sortable_iters<I, S, Comp, Proj>
    GENEX_INLINE constexpr auto operator()(
      I first, I middle, S last, Comp comp = {}, Proj proj = {}) const -> I {
      auto end = iterators::next(middle, std::move(last));
      auto less = genex::detail::projected_less<Comp, Proj>{comp, proj};
      algorithms::detail::partial_sort_any(std::move(first), std::move(middle), end, less);
      return end;
    }

    /// Puts the lowest elements before "middle", in order. The rest are left in
    /// any order after it. Returns the end.
    template <
      typename Rng, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::partially_sortable_range<Rng, Comp, Proj>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, iterator_t<Rng> middle, Comp comp = {},
      Proj proj = {}) const -> borrowed_iterator_t<Rng> {
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);
      return (*this)(
        std::move(first), std::move(middle), std::move(last),
        std::move(comp), std::move(proj));
    }
  };

  export inline constexpr partial_sort_fn partial_sort{};
}
