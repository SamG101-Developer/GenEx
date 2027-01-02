module;
#include <genex/detail/macros.hpp>

export module genex.detail.reachable_end;
import std;

export namespace genex::detail {
  /// The end of a range whose elements can't be counted without testing each of
  /// them, like a "filter". It turns into an iterator for anything that starts
  /// from the end and goes backwards, like "reverse". Being a different type is
  /// what stops anything else from counting them, as it would if the end was an
  /// iterator to begin with: collecting a "filter" would test everything twice.
  ///
  /// Loops compare with "S", the sentinel that the range would've had otherwise.
  /// Comparing with the iterator instead made "filter | transform" much slower to
  /// collect on GCC.
  template <std::bidirectional_iterator I, std::sentinel_for<I> S = I>
  struct reachable_end {
    I at;
    GENEX_NO_UNIQUE_ADDRESS S st;

    GENEX_INLINE constexpr reachable_end() = default;

    GENEX_INLINE constexpr reachable_end(I at, S st) :
      at(std::move(at)), st(std::move(st)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr operator I() const {
      return at;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const I &self, const reachable_end &that) -> bool {
      return self == that.st;
    }
  };

  /// The end of an adaptor over "I" and "S", given an iterator that's there, and
  /// the sentinel for it. It's only the iterator itself if what's being adapted
  /// can be counted.
  template <typename I, typename S, typename Last, typename End>
  [[nodiscard]] GENEX_INLINE constexpr auto make_end(Last last, End end) {
    return reachable_end<Last, End>(std::move(last), std::move(end));
  }

  template <typename I, typename S, typename Last, typename End>
  requires (std::same_as<I, S> or std::sized_sentinel_for<S, I>)
  [[nodiscard]] GENEX_INLINE constexpr auto make_end(Last last, End) -> Last {
    return last;
  }
}
