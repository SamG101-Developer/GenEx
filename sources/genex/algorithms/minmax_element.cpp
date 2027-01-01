module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.minmax_element;
import genex.concepts;
import genex.detail.extreme_element;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I, typename S, typename Comp, typename Proj>
  concept minmaxable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_strict_weak_order<Comp, projected<I, Proj>>;

  template <typename Rng, typename Comp, typename Proj>
  concept minmaxable_range =
    forward_range<Rng> and
    minmaxable_iters<iterator_t<Rng>, sentinel_t<Rng>, Comp, Proj>;
}

namespace genex {
  /// The lowest and highest elements of a range.
  export template <typename T>
  struct minmax_result {
    T min;
    T max;
  };
}

namespace genex::algorithms::detail::impl {
  template <typename T, typename I, typename S, typename Comp, typename Proj>
  requires concepts::minmaxable_iters<I, S, Comp, Proj>
  constexpr auto do_minmax_element(
    I first, S last, Comp comp, Proj proj) -> minmax_result<T> {
    GENEX_ASSERT(first != last);
    auto [lowest, highest] = extreme_elements(
      std::move(first), std::move(last), std::move(comp), std::move(proj));
    return {*lowest, *highest};
  }
}

namespace genex {
  struct minmax_element_fn {
    template <
      typename I, typename S, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::minmaxable_iters<I, S, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, Comp comp = {},
      Proj proj = {}) const -> minmax_result<iter_reference_t<I>> {
      return algorithms::detail::impl::do_minmax_element<iter_reference_t<I>>(
        std::move(first), std::move(last),
        std::move(comp), std::move(proj));
    }

    /// The elements that "min_element" and "max_element" would give, from a range
    /// that can't be empty. Where several are equal, both are the first of them.
    template <
      typename Rng, typename Comp = operations::lt,
      typename Proj = meta::identity>
    requires algorithms::detail::concepts::minmaxable_range<Rng, Comp, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Comp comp = {},
      Proj proj = {}) const -> minmax_result<borrowed_reference_t<Rng>> {
      auto [first, last] = iterators::iter_pair(rng);
      return algorithms::detail::impl::do_minmax_element<borrowed_reference_t<Rng>>(
        std::move(first), std::move(last),
        std::move(comp), std::move(proj));
    }
  };

  export inline constexpr minmax_element_fn minmax_element{};
}
