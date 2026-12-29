module;
#include <genex/detail/macros.hpp>

export module genex.detail.inner_range;
import genex.concepts;
import std;

export namespace genex::detail {
  /// The type of the ranges inside a nested one, as they're seen through its
  /// iterator. "iter_value_t" always drops the "const", but the inner ranges of
  /// a "const" container are "const" too, and have a different iterator. One
  /// that's returned by value is whatever it gets stored as.
  template <std::input_iterator I>
  using inner_range_t = std::conditional_t<
    std::is_reference_v<iter_reference_t<I>>,
    std::remove_reference_t<iter_reference_t<I>>,
    iter_value_t<I>>;

  /// Gets the inner range that an iterator is on, and keeps it alive if nothing
  /// else will. That's only when it's returned by value, and its iterators need
  /// it to still be there.
  template <std::input_iterator I>
  struct inner_range_holder {
    static constexpr bool owns =
      not std::is_reference_v<iter_reference_t<I>> and
      not non_dangling_range<iter_value_t<I>>;

    using cache_t = std::conditional_t<
      owns, std::shared_ptr<iter_value_t<I>>, std::monostate>;
    GENEX_NO_UNIQUE_ADDRESS cache_t cache;

    GENEX_INLINE constexpr auto load(const I &it) -> decltype(auto) {
      if constexpr (owns) {
        cache = std::make_shared<iter_value_t<I>>(*it);
        return (*cache);
      }
      else {
        return static_cast<iter_reference_t<I>>(*it);
      }
    }
  };
}
