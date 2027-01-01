module;
#include <genex/detail/macros.hpp>

export module genex.detail.block_test;
import genex.concepts;
import genex.detail.partition_impl;
import std;

export namespace genex::detail {
  /// How many elements are tested at once, which is as many as fit in a mask.
  inline constexpr auto test_block_size = 32;

  /// Whether it pays to test a block of elements before acting on any of them.
  /// That depends on the compiler vectorizing the test, which it does for plain
  /// values of these sizes. Smaller ones compact slower this way when what's
  /// removed is scattered, and for bigger ones it makes no consistent difference.
  template <typename I>
  concept block_testable_elements =
    algorithms::detail::cheap_elements<I> and
    std::contiguous_iterator<I> and
    std::is_scalar_v<iter_value_t<I>> and
    not std::is_enum_v<iter_value_t<I>> and
    (sizeof(iter_value_t<I>) == 4 or sizeof(iter_value_t<I>) == 8);

  /// As wide as an element, so the results line up with the comparisons.
  template <typename I>
  using block_flag_t = std::conditional_t<
    sizeof(iter_value_t<I>) == 4, std::uint32_t, std::uint64_t>;

  /// The bit for each element of a block. Looking these up is much faster than
  /// shifting where there's no instruction to shift each of a vector differently.
  template <typename Flag>
  inline constexpr auto block_bits = [] {
    auto bits = std::array<Flag, test_block_size>{};
    // Not "0uz", which makes MSVC crash (C1001) in the views that use this.
    for (auto i = std::size_t{0}; i < bits.size(); ++i) { bits[i] = Flag{1} << i; }
    return bits;
  }();

  /// Writes the elements of the block at "first" that "test(...)" says to keep to
  /// "dest", in order, and returns the end of them. The test is given an iterator.
  /// None of the testing branches, so that it can be vectorized, and none of the
  /// block is written to until it's done.
  template <typename I, typename Out, typename Test>
  constexpr auto copy_kept_block(const I first, Out dest, Test &test) -> Out {
    using flag_t = block_flag_t<I>;
    using diff_t = iter_difference_t<I>;
    flag_t kept GENEX_INDETERMINATE[test_block_size];
    for (auto i = diff_t{0}; i < test_block_size; ++i) {
      // All of the bits rather than 1, as that's what a vector comparison gives.
      // Before 17, GCC doesn't vectorize a test like "x % 2" if it's stored as 1.
      kept[i] = flag_t{0} - static_cast<flag_t>(static_cast<bool>(test(first + i)));
    }
    auto count = flag_t{0};
    for (auto i = diff_t{0}; i < test_block_size; ++i) { count -= kept[i]; }

    if (count == test_block_size) {
      // Copying a block onto itself would make a test that looks at the element
      // before the next one wait for it to be written.
      if constexpr (std::same_as<I, Out>) {
        if (dest == first) { return dest + test_block_size; }
      }
      return std::copy(first, first + test_block_size, dest);
    }
    if (count == 0) { return dest; }

    // Going through the bits only takes as long as there are elements to keep,
    // and where each is written doesn't have to wait for a flag to be loaded.
    auto bits = flag_t{0};
    for (auto i = diff_t{0}; i < test_block_size; ++i) {
      bits |= kept[i] & std::data(block_bits<flag_t>)[i];
    }
    for (auto mask = static_cast<std::uint32_t>(bits); mask != 0; mask &= mask - 1) {
      *dest = first[static_cast<diff_t>(std::countr_zero(mask))];
      ++dest;
    }
    return dest;
  }

  /// Moves the elements that "test(...)" says to keep to the front, in order, and
  /// returns the end of them. Most blocks of predictable data are kept or removed
  /// as a whole. The element before the one being tested hasn't been written over,
  /// so a test can look at that too.
  template <typename I, typename Test>
  requires block_testable_elements<I>
  constexpr auto compact_blocks(I first, const I last, Test test) -> I {
    auto dest = first;
    for (; last - first >= test_block_size; first += test_block_size) {
      dest = copy_kept_block(first, dest, test);
    }

    for (; first != last; ++first) {
      const bool kept = test(first);
      *dest = *first;
      dest += kept;
    }
    return dest;
  }
}
