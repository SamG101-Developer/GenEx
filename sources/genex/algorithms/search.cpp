module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.search;
import genex.algorithms.equals;
import genex.algorithms.find;
import genex.concepts;
import genex.detail.algorithm_concepts;
import genex.detail.libc_scan;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import genex.subrange;
import std;

namespace genex::algorithms::detail::concepts {
  template <
    typename Rng1, typename Rng2, typename Comp, typename Proj1, typename Proj2>
  concept searchable_range =
    forward_range<Rng1> and
    forward_range<Rng2> and
    matchable_range<Rng1, Rng2, Comp, Proj1, Proj2>;

  template <
    typename I1, typename S1, typename I2, typename S2,
    typename Comp, typename Proj1, typename Proj2>
  concept libc_searchable_iters =
    genex::detail::libc_equal_usable<I1, S1, I2, S2, Comp, Proj1, Proj2> and
    genex::detail::libc_find_usable<I1, S1, iter_value_t<I2>, Proj1>;
}

namespace genex::algorithms::detail::impl {
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  constexpr auto do_search(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> subrange<I1> {
    for (;; ++first1) {
      auto current1 = first1;
      for (auto current2 = first2;; ++current1, ++current2) {
        if (current2 == last2) { return subrange<I1>(std::move(first1), std::move(current1)); }
        if (current1 == last1) { return subrange<I1>(current1, current1); }
        if (not meta::invoke(comp, meta::invoke(proj1, *current1), meta::invoke(proj2, *current2))) { break; }
      }
    }
  }

  /// Finds each place that the first element is with libc, and then compares the
  /// rest of them there.
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::libc_searchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2>
  constexpr auto do_search(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp, Proj1, Proj2) -> subrange<I1> {
    const auto count = static_cast<iter_difference_t<I1>>(last2 - first2);
    if (count == 0) { return subrange<I1>(first1, first1); }

    const auto end = first1 + (last1 - first1);
    const auto rest = genex::subrange(first2 + 1, last2);
    while (end - first1 >= count) {
      const auto starts_end = end - (count - 1);
      first1 = genex::find(first1, starts_end, *first2);
      if (first1 == starts_end) { break; }
      if (genex::equals(genex::subrange(first1 + 1, first1 + count), rest)) {
        return subrange<I1>(first1, first1 + count);
      }
      ++first1;
    }
    return subrange<I1>(end, end);
  }
}

namespace genex {
  struct search_fn {
    /// The first place that all of "pattern" appears in the range, which is
    /// empty and at the end if there isn't one. Like any other array, a string
    /// literal's range includes its terminator, so use a "std::string_view" for
    /// one.
    template <
      typename Rng1, typename Rng2, typename Comp = operations::eq,
      typename Proj1 = meta::identity, typename Proj2 = meta::identity>
    requires algorithms::detail::concepts::searchable_range<
      Rng1, Rng2, Comp, Proj1, Proj2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng, Rng2 &&pattern, Comp comp = {}, Proj1 proj1 = {},
      Proj2 proj2 = {}) const -> borrowed_subrange_t<Rng1> {
      auto [first1, last1] = iterators::iter_pair(rng);
      auto [first2, last2] = iterators::iter_pair(pattern);
      return algorithms::detail::impl::do_search(
        std::move(first1), std::move(last1),
        std::move(first2), std::move(last2),
        std::move(comp), std::move(proj1), std::move(proj2));
    }
  };

  export inline constexpr search_fn search{};
}
