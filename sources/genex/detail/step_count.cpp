module;
#include <genex/detail/macros.hpp>

export module genex.detail.step_count;
import std;

export namespace genex::detail {
  /// A step no wider than the range it's taken over, as anything wider gives
  /// the same single step. This keeps positions from overflowing, and an
  /// unsigned step from turning negative. A narrower type can't do either, and
  /// is left as it is so that a constant step stays one after inlining.
  template <typename Diff, std::integral Int>
  [[nodiscard]] GENEX_INLINE constexpr auto bounded_step(
    const Diff total, const Int step) noexcept -> Diff {
    if constexpr (sizeof(Int) < sizeof(Diff)) {
      return static_cast<Diff>(step);
    }
    else {
      return static_cast<std::uintmax_t>(step) < static_cast<std::uintmax_t>(total)
        ? static_cast<Diff>(step) : std::max(total, Diff{1});
    }
  }

  /// How many steps it takes to cover a range, counting a partial last one.
  template <typename Diff, std::integral Int>
  [[nodiscard]] GENEX_INLINE constexpr auto step_count(
    const Diff total, const Int step) noexcept -> Diff {
    const auto width = bounded_step(total, step);
    return total / width + (total % width != 0);
  }
}
