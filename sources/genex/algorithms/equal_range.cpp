module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.equal_range;
import genex.algorithms.lower_bound;
import genex.algorithms.upper_bound;
import genex.concepts;
import genex.iterators.iter_pair;
import genex.iterators.next;
import genex.meta;
import genex.operations.cmp;
import genex.subrange;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I, typename S, typename E, typename Comp, typename Proj>
  concept equal_rangeable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_strict_weak_order<
      Comp, projected<I, Proj>, std::remove_cvref_t<E> const*>;

  template <typename Rng, typename E, typename Comp, typename Proj>
  concept equal_rangeable_range =
    forward_range<Rng> and
    equal_rangeable_iters<iterator_t<Rng>, sentinel_t<Rng>, E, Comp, Proj>;
}

namespace genex {
  struct equal_range_fn {
    template <
      typename I, typename S, typename E, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::equal_rangeable_iters<
      I, S, E, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, const E &elem, Comp comp = {},
      Proj proj = {}) const -> subrange<I> {
      auto end = iterators::next(first, std::move(last));
      auto lower = genex::lower_bound(std::move(first), end, elem, comp, proj);
      auto upper = genex::upper_bound(
        lower, std::move(end), elem, std::move(comp), std::move(proj));
      return subrange<I>(std::move(lower), std::move(upper));
    }

    /// Every element of a sorted range that is equal to "elem". If there are
    /// none, it's empty, and is where one could be inserted.
    template <
      typename Rng, typename E, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::equal_rangeable_range<
      Rng, E, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, const E &elem, Comp comp = {},
      Proj proj = {}) const -> borrowed_subrange_t<Rng> {
      auto [first, last] = iterators::iter_pair(rng);
      return (*this)(
        std::move(first), std::move(last), elem,
        std::move(comp), std::move(proj));
    }
  };

  export inline constexpr equal_range_fn equal_range{};
}
