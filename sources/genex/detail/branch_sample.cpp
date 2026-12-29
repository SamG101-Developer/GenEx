export module genex.detail.branch_sample;
import std;

export namespace genex::actions::detail {
  /// How many elements to look at before choosing how to handle the next
  /// stretch of them, and how long that stretch is.
  inline constexpr auto branch_sample_size = 64;
  inline constexpr auto branch_stretch_size = 1024;

  /// How often a sample goes from keeping an element to not keeping the next,
  /// or back. The more it does, the more often a branch on it is mispredicted.
  /// Bit "i" of "mask" is whether the i-th of "count" elements was kept.
  [[nodiscard]] constexpr auto count_flips(
    const std::uint64_t mask, const std::ptrdiff_t count) noexcept -> int {
    if (count < 2) { return 0; }
    const auto pairs = ~std::uint64_t{0} >> (65 - count);
    return std::popcount((mask ^ (mask >> 1)) & pairs);
  }
}
