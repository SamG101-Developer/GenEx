module;
#include <genex/detail/macros.hpp>

export module genex.detail.keep_if;
import genex.concepts;
import genex.detail.branch_sample;
import genex.detail.partition_impl;
import genex.iterators.access;
import std;

namespace genex::actions::detail {
  /// Whether it pays to test a block of elements before moving any of them. That
  /// depends on the compiler vectorizing the test, which it does for plain values
  /// of these sizes. Smaller ones compact slower this way when what's removed is
  /// scattered, and for bigger ones it makes no consistent difference.
  template <typename I>
  concept block_testable_elements =
    algorithms::detail::cheap_elements<I> and
    std::contiguous_iterator<I> and
    std::is_scalar_v<iter_value_t<I>> and
    (sizeof(iter_value_t<I>) == 4 or sizeof(iter_value_t<I>) == 8);

  /// Keeps the elements "keep(...)" says to, in order, in a single pass: each
  /// is moved straight to its final place, and everything left over is erased
  /// at once. Erasing one at a time would shift the whole tail for every
  /// element removed. Elements that can't be assigned to, such as a std::set's,
  /// have no choice but to be erased individually.
  export template <typename Rng, typename Keep>
  constexpr auto keep_if(Rng &rng, Keep keep) -> void {
    auto first = iterators::begin(rng);
    auto last = iterators::end(rng);
    while (first != last) {
      if (keep(*first)) { ++first; }
      else {
        first = rng.erase(first);
        last = iterators::end(rng);
      }
    }
  }

  export template <typename Rng, typename Keep>
  requires permutable<iterator_t<Rng>>
  constexpr auto keep_if(Rng &rng, Keep keep) -> void {
    auto first = iterators::begin(rng);
    auto last = iterators::end(rng);
    while (first != last and keep(*first)) { ++first; }
    if (first == last) { return; }

    auto dest = first;
    ++first;
    if constexpr (algorithms::detail::cheap_elements<iterator_t<Rng>>) {
      // A branch is wrong half the time when "keep" can't be guessed, and always
      // writing is slower when it can, so which to use is decided by the data:
      // a sample that often flips between keeping and removing means the branch
      // will be mispredicted enough to cost more than the writes do. What's at
      // "dest" has already been moved along or removed, so it can be overwritten.
      using diff_t = iter_difference_t<iterator_t<Rng>>;
      constexpr auto sample = diff_t{branch_sample_size};
      constexpr auto stretch = diff_t{branch_stretch_size};
      constexpr auto hard_flips = 8;
      while (first != last) {
        const auto sampled = std::min(last - first, sample);
        auto mask = std::uint64_t{0};
        for (auto i = diff_t{0}; i < sampled; ++i) {
          mask |= static_cast<std::uint64_t>(static_cast<bool>(keep(first[i]))) << i;
        }
        const auto hard = count_flips(mask, sampled) >= hard_flips;
        for (; mask != 0; mask &= mask - 1) {
          *dest = first[static_cast<diff_t>(std::countr_zero(mask))];
          ++dest;
        }
        first += sampled;

        const auto stop = first + std::min(last - first, stretch);
        if (hard) {
          for (; first != stop; ++first) {
            const bool kept = keep(*first);
            *dest = *first;
            dest += kept;
          }
        }
        else {
          for (; first != stop; ++first) {
            if (keep(*first)) {
              *dest = *first;
              ++dest;
            }
          }
        }
      }
    }
    else {
      for (; first != last; ++first) {
        if (keep(*first)) {
          *dest = std::move(*first);
          ++dest;
        }
      }
    }
    rng.erase(std::move(dest), std::move(last));
  }

  /// Testing a block without acting on any of it has no branches, so it can be
  /// vectorized. Most blocks of predictable data are then kept or removed as a
  /// whole, and the rest are compacted without a branch to mispredict.
  export template <typename Rng, typename Keep>
  requires permutable<iterator_t<Rng>> and block_testable_elements<iterator_t<Rng>>
  constexpr auto keep_if(Rng &rng, Keep keep) -> void {
    using diff_t = iter_difference_t<iterator_t<Rng>>;
    // As wide as an element, so the results line up with the comparisons.
    using flag_t = std::conditional_t<
      sizeof(iter_value_t<iterator_t<Rng>>) == 4, std::uint32_t, std::uint64_t>;
    constexpr auto block = diff_t{32};

    auto first = iterators::begin(rng);
    auto last = iterators::end(rng);
    auto dest = first;
    for (; last - first >= block; first += block) {
      flag_t kept GENEX_INDETERMINATE[block];
      for (auto i = diff_t{0}; i < block; ++i) {
        // Casting the result instead stops GCC vectorizing a test like "x % 2".
        kept[i] = keep(first[i]) ? flag_t{1} : flag_t{0};
      }
      auto count = flag_t{0};
      for (auto i = diff_t{0}; i < block; ++i) { count += kept[i]; }

      if (count == block) {
        if (dest != first) { std::copy(first, first + block, dest); }
        dest += block;
      }
      else if (count != 0) {
        for (auto i = diff_t{0}; i < block; ++i) {
          *dest = first[i];
          dest += static_cast<diff_t>(kept[i]);
        }
      }
    }

    for (; first != last; ++first) {
      const bool kept = keep(*first);
      *dest = *first;
      dest += kept;
    }
    rng.erase(std::move(dest), std::move(last));
  }
}
