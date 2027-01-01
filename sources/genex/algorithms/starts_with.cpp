module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.starts_with;
import genex.algorithms.equals;
import genex.concepts;
import genex.detail.algorithm_concepts;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import genex.subrange;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename I1, typename S1, typename I2, typename S2>
  concept sized_prefixable_iters =
    std::random_access_iterator<I1> and
    std::sized_sentinel_for<S1, I1> and
    std::random_access_iterator<I2> and
    std::sized_sentinel_for<S2, I2>;
}

namespace genex::algorithms::detail::impl {
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::matchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2>
  constexpr auto do_starts_with(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> bool {
    for (; first2 != last2; ++first1, ++first2) {
      if (first1 == last1) { return false; }
      if (not meta::invoke(comp, meta::invoke(proj1, *first1), meta::invoke(proj2, *first2))) { return false; }
    }
    return true;
  }

  // "equals" can hand plain elements to libc.
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::matchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2>
    and concepts::sized_prefixable_iters<I1, S1, I2, S2>
  constexpr auto do_starts_with(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> bool {
    const auto count = static_cast<std::ptrdiff_t>(last2 - first2);
    if (static_cast<std::ptrdiff_t>(last1 - first1) < count) { return false; }
    return genex::equals(
      genex::subrange(first1, first1 + static_cast<iter_difference_t<I1>>(count)),
      genex::subrange(first2, last2),
      std::move(comp), std::move(proj1), std::move(proj2));
  }
}

namespace genex {
  struct starts_with_fn {
    /// Whether the first range begins with all of the second. Like any other
    /// array, a string literal's range includes its terminator, so use a
    /// "std::string_view" for one.
    template <
      typename Rng1, typename Rng2, typename Comp = operations::eq,
      typename Proj1 = meta::identity, typename Proj2 = meta::identity>
    requires algorithms::detail::concepts::matchable_range<
      Rng1, Rng2, Comp, Proj1, Proj2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng, Rng2 &&prefix, Comp comp = {}, Proj1 proj1 = {},
      Proj2 proj2 = {}) const -> bool {
      auto [first1, last1] = iterators::iter_pair(rng);
      auto [first2, last2] = iterators::iter_pair(prefix);
      return algorithms::detail::impl::do_starts_with(
        std::move(first1), std::move(last1),
        std::move(first2), std::move(last2),
        std::move(comp), std::move(proj1), std::move(proj2));
    }
  };

  export inline constexpr starts_with_fn starts_with{};
}
