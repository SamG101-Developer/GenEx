module;
#include <genex/detail/macros.hpp>

export module genex.detail.sized_fill_iterator;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.advance;
import std;

export namespace genex::detail {
  /// Hands a container the number of elements to expect, so it can allocate
  /// once and fill in a single loop. A view that returns prvalues has to call
  /// itself an input iterator, which is right everywhere except here, where the
  /// size is known anyway and each element is only read once.
  template <typename I>
  struct sized_fill_iterator : iterator_ops<sized_fill_iterator<I>> {
    I it;
    std::ptrdiff_t left = 0;

    using value_type = iter_value_t<I>;
    using reference = iter_reference_t<I>;
    using pointer = void;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::random_access_iterator_tag;

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return *it;
    }

    GENEX_INLINE constexpr auto next() -> void {
      ++it;
      --left;
    }

    GENEX_INLINE constexpr auto prev() -> void
    requires std::bidirectional_iterator<I> {
      --it;
      ++left;
    }

    /// Standard libraries are free to use any of this once told it's random
    /// access, even if it means walking.
    GENEX_INLINE constexpr auto advance_by(
      const difference_type n) -> void {
      iterators::advance(it, static_cast<iter_difference_t<I>>(n));
      left -= n;
    }

    GENEX_INLINE constexpr auto distance_to(
      const sized_fill_iterator &that) const -> difference_type {
      return left - that.left;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const sized_fill_iterator &self,
      const sized_fill_iterator &that) -> bool {
      return self.left == that.left;
    }
  };
}
