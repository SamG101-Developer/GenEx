module;
#include <genex/detail/macros.hpp>

export module genex.detail.before_end;
import genex.concepts;
import genex.detail.sized_slice;
import genex.iterators.access;
import genex.iterators.distance;
import genex.iterators.next;
import genex.iterators.prev;
import std;

export namespace genex::detail {
  /// The position with "n" elements after it, or the start if there are fewer.
  /// A container that knows its size doesn't have to be counted, and can be
  /// walked from whichever end is nearer.
  template <typename Rng, std::integral Int>
  [[nodiscard]] constexpr auto before_end(
    Rng &rng, const Int n) -> iterator_t<Rng> {
    using diff_t = range_difference_t<Rng>;
    auto size = diff_t{};
    if constexpr (sized_container<Rng>) {
      size = static_cast<diff_t>(rng.size());
    }
    else {
      size = static_cast<diff_t>(
        iterators::distance(iterators::begin(rng), iterators::end(rng)));
    }

    const auto after = bounded_count(n, size);
    const auto before = size - after;
    if constexpr (
      std::bidirectional_iterator<iterator_t<Rng>> and
      std::same_as<iterator_t<Rng>, sentinel_t<Rng>>) {
      if (after < before) { return iterators::prev(iterators::end(rng), after); }
    }
    return iterators::next(iterators::begin(rng), before);
  }
}
