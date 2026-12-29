module;
#include <genex/detail/macros.hpp>

export module genex.detail.sized_slice;
import genex.concepts;
import genex.detail.counted_iterator;
import genex.iterators.next;
import genex.subrange;
import std;

export namespace genex::detail {
  /// A container that knows its size, where its iterators alone don't. A view's
  /// "size" doesn't count, as it may have to walk everything to work it out.
  template <typename Rng>
  concept sized_container =
    has_member_size<Rng> and
    not enable_view<std::remove_cvref_t<Rng>> and
    not std::sized_sentinel_for<sentinel_t<Rng>, iterator_t<Rng>>;

  /// The part of "n" that fits in a range of this size. It's compared before
  /// it's converted, so a huge unsigned count can't turn negative.
  template <typename Diff, std::integral Int>
  [[nodiscard]] GENEX_INLINE constexpr auto bounded_count(
    const Int n, const Diff size) noexcept -> Diff {
    if constexpr (std::signed_integral<Int>) {
      if (n < 0) { return Diff{0}; }
    }
    return static_cast<std::uintmax_t>(n) < static_cast<std::uintmax_t>(size)
      ? static_cast<Diff>(n) : size;
  }

  /// The "count" elements from "first", which have to exist. The count alone
  /// says where this ends, so nothing is compared to the original end.
  template <typename I>
  [[nodiscard]] GENEX_INLINE constexpr auto counted_subrange(
    I first, const iter_difference_t<I> count) {
    return genex::subrange(
      counted_iterator(std::move(first), count),
      counted_sentinel<unreachable_sentinel>{});
  }

  /// With random access the end is just another iterator, so there's nothing to
  /// count either, and the result can be used from the back.
  template <typename I>
  requires std::random_access_iterator<I>
  [[nodiscard]] GENEX_INLINE constexpr auto counted_subrange(
    I first, const iter_difference_t<I> count) {
    auto last = first + count;
    return genex::subrange(std::move(first), std::move(last));
  }

  /// The elements from "n" up to "m", of a range with "size" of them.
  template <typename I, std::integral Int>
  [[nodiscard]] GENEX_INLINE constexpr auto sized_slice(
    I first, const iter_difference_t<I> size, const Int n, const Int m) {
    const auto lo = bounded_count(n, size);
    const auto hi = std::max(lo, bounded_count(m, size));
    return counted_subrange(iterators::next(std::move(first), lo), hi - lo);
  }
}
