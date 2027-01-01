module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.mismatch;
import genex.concepts;
import genex.detail.algorithm_concepts;
import genex.detail.first_index;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <
    typename I1, typename S1, typename I2, typename S2,
    typename Comp, typename Proj1, typename Proj2>
  concept block_mismatchable_iters =
    matchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2> and
    std::same_as<iter_value_t<I1>, iter_value_t<I2>> and
    genex::detail::block_comparable_iters<I1, S1, Comp, Proj1> and
    genex::detail::block_comparable_iters<I2, S2, Comp, Proj2>;
}

namespace genex {
  /// Where two ranges first differ, in each of them.
  export template <typename I1, typename I2>
  struct mismatch_result {
    GENEX_NO_UNIQUE_ADDRESS I1 in1;
    GENEX_NO_UNIQUE_ADDRESS I2 in2;
  };
}

namespace genex::algorithms::detail::impl {
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::matchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2>
  constexpr auto do_mismatch(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> mismatch_result<I1, I2> {
    for (; first1 != last1 and first2 != last2; ++first1, ++first2) {
      if (not meta::invoke(comp, meta::invoke(proj1, *first1), meta::invoke(proj2, *first2))) { break; }
    }
    return {std::move(first1), std::move(first2)};
  }

  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::block_mismatchable_iters<I1, S1, I2, S2, Comp, Proj1, Proj2>
  constexpr auto do_mismatch(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1, Proj2) -> mismatch_result<I1, I2> {
    const auto count = std::min<std::ptrdiff_t>(last1 - first1, last2 - first2);
    const auto i = genex::detail::first_index_by_block<iter_value_t<I1>>(
      count, [&](const std::ptrdiff_t n) -> bool { return not comp(first1[n], first2[n]); });
    return {first1 + i, first2 + i};
  }
}

namespace genex {
  struct mismatch_fn {
    /// Where the two ranges first differ. If one is the start of the other, that
    /// is the end of the shorter one.
    template <
      typename Rng1, typename Rng2, typename Comp = operations::eq,
      typename Proj1 = meta::identity, typename Proj2 = meta::identity>
    requires algorithms::detail::concepts::matchable_range<
      Rng1, Rng2, Comp, Proj1, Proj2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2, Comp comp = {}, Proj1 proj1 = {},
      Proj2 proj2 = {}) const
      -> mismatch_result<borrowed_iterator_t<Rng1>, borrowed_iterator_t<Rng2>> {
      auto [first1, last1] = iterators::iter_pair(rng1);
      auto [first2, last2] = iterators::iter_pair(rng2);
      auto result = algorithms::detail::impl::do_mismatch(
        std::move(first1), std::move(last1),
        std::move(first2), std::move(last2),
        std::move(comp), std::move(proj1), std::move(proj2));
      return {std::move(result.in1), std::move(result.in2)};
    }
  };

  export inline constexpr mismatch_fn mismatch{};
}
