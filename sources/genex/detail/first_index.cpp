module;
#include <genex/detail/macros.hpp>

export module genex.detail.first_index;
import genex.concepts;
import genex.meta;
import genex.operations.cmp;
import std;

export namespace genex::detail {
  template <typename Comp>
  concept plain_comparison =
    std::same_as<Comp, operations::eq> or
    std::same_as<Comp, operations::lt> or
    std::same_as<Comp, operations::gt>;

  /// Numbers in memory that are compared as they are. Comparing more of them
  /// than are needed can't be noticed, and the compiler can do several at once.
  template <typename I, typename S, typename Comp, typename Proj>
  concept block_comparable_iters =
    std::contiguous_iterator<I> and
    std::sized_sentinel_for<S, I> and
    std::is_arithmetic_v<iter_value_t<I>> and
    sizeof(iter_value_t<I>) <= 8 and
    not std::is_volatile_v<std::remove_reference_t<iter_reference_t<I>>> and
    plain_comparison<Comp> and
    std::same_as<Proj, meta::identity>;

  /// The first index below "count" that "test(i)" is true for, or "count".
  template <typename Int, typename Test>
  GENEX_INLINE constexpr auto first_index(const Int count, Test test) -> Int {
    auto i = Int{0};
    while (i < count and not test(i)) { ++i; }
    return i;
  }

  /// The same, but it tests a block at a time without stopping part way through,
  /// so that it can be vectorized, and only then looks for where in the block it
  /// was. "T" is the type being compared: flags as wide as it line up with the
  /// comparisons. The first few are tested one by one, so that finding one early
  /// doesn't pay for a whole block.
  template <typename T, typename Int, typename Test>
  GENEX_INLINE constexpr auto first_index_by_block(const Int count, Test test) -> Int {
    // At compile time, the elements past the answer may not be initialised.
    if consteval { return first_index(count, test); }
    else {
      using hits_t = std::conditional_t<
        sizeof(T) == 1, std::uint8_t, std::conditional_t<
        sizeof(T) == 2, std::uint16_t, std::conditional_t<
        sizeof(T) == 4, std::uint32_t, std::uint64_t>>>;
      constexpr auto head = Int{8};
      constexpr auto block = Int{sizeof(T) <= 2 ? 64 : 32};

      auto i = Int{0};
      for (; i < count and i < head; ++i) {
        if (test(i)) { return i; }
      }
      for (; count - i >= block; i += block) {
        auto hits = hits_t{0};
        for (auto j = Int{0}; j < block; ++j) { hits |= static_cast<hits_t>(test(i + j)); }
        if (hits != 0) { break; }
      }
      while (i < count and not test(i)) { ++i; }
      return i;
    }
  }
}
