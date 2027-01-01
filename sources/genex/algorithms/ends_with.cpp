module;
#include <genex/detail/macros.hpp>

export module genex.algorithms.ends_with;
import genex.algorithms.equals;
import genex.concepts;
import genex.detail.algorithm_concepts;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.iterators.next;
import genex.meta;
import genex.operations.cmp;
import genex.subrange;
import std;

namespace genex::algorithms::detail::concepts {
  template <
    typename Rng1, typename Rng2, typename Comp, typename Proj1, typename Proj2>
  concept suffixable_range =
    forward_range<Rng1> and
    forward_range<Rng2> and
    matchable_range<Rng1, Rng2, Comp, Proj1, Proj2>;

  /// Whether the ends can be walked back from, without going through either
  /// range to find out how long it is.
  template <typename I1, typename S1, typename I2, typename S2>
  concept backward_suffixable_iters =
    std::bidirectional_iterator<I1> and
    std::same_as<I1, S1> and
    std::bidirectional_iterator<I2> and
    std::same_as<I2, S2> and
    not (std::random_access_iterator<I1> and std::random_access_iterator<I2>);
}

namespace genex::algorithms::detail::impl {
  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  constexpr auto do_ends_with(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> bool {
    const auto extra = iterators::distance(first1, last1) - iterators::distance(first2, last2);
    if (extra < 0) { return false; }
    auto start = iterators::next(std::move(first1), static_cast<iter_difference_t<I1>>(extra));
    return genex::equals(
      genex::subrange(std::move(start), std::move(last1)),
      genex::subrange(std::move(first2), std::move(last2)),
      std::move(comp), std::move(proj1), std::move(proj2));
  }

  template <
    typename I1, typename S1, typename I2, typename S2, typename Comp,
    typename Proj1, typename Proj2>
  requires concepts::backward_suffixable_iters<I1, S1, I2, S2>
  constexpr auto do_ends_with(
    I1 first1, S1 last1, I2 first2, S2 last2, Comp comp,
    Proj1 proj1, Proj2 proj2) -> bool {
    while (last2 != first2) {
      if (last1 == first1) { return false; }
      --last1;
      --last2;
      if (not meta::invoke(comp, meta::invoke(proj1, *last1), meta::invoke(proj2, *last2))) { return false; }
    }
    return true;
  }
}

namespace genex {
  struct ends_with_fn {
    /// Whether the first range finishes with all of the second. Like any other
    /// array, a string literal's range includes its terminator, so use a
    /// "std::string_view" for one.
    template <
      typename Rng1, typename Rng2, typename Comp = operations::eq,
      typename Proj1 = meta::identity, typename Proj2 = meta::identity>
    requires algorithms::detail::concepts::suffixable_range<
      Rng1, Rng2, Comp, Proj1, Proj2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng, Rng2 &&suffix, Comp comp = {}, Proj1 proj1 = {},
      Proj2 proj2 = {}) const -> bool {
      auto [first1, last1] = iterators::iter_pair(rng);
      auto [first2, last2] = iterators::iter_pair(suffix);
      return algorithms::detail::impl::do_ends_with(
        std::move(first1), std::move(last1),
        std::move(first2), std::move(last2),
        std::move(comp), std::move(proj1), std::move(proj2));
    }
  };

  export inline constexpr ends_with_fn ends_with{};
}
