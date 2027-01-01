module;
#include <genex/detail/macros.hpp>

export module genex.detail.append_kept;
import genex.concepts;
import genex.detail.block_test;
import genex.detail.partition_impl;
import std;

export namespace genex::detail {
  /// Whether some of these elements can be copied to a small buffer, and then
  /// added to the end of "Out" from there. A view builds its own concept from
  /// this, as that's the name that shows up when a call doesn't compile.
  template <typename I, typename S, typename Out>
  concept block_appendable_iters =
    algorithms::detail::cheap_elements<I> and
    std::is_trivially_default_constructible_v<iter_value_t<I>> and
    std::sized_sentinel_for<S, I> and
    has_member_reserve<Out> and
    has_member_push_back<Out> and
    requires(Out &out, const iter_value_t<I> *p) { out.insert(out.end(), p, p); };

  /// Adds the elements "keep(...)" says to onto the end of "out", in order.
  /// Every element is written to a small buffer, and only where the next one
  /// goes depends on what "keep" says. That leaves no branch on it to
  /// mispredict, and the container is given each block in one go.
  template <typename I, typename S, typename Out, typename Keep>
  requires block_appendable_iters<I, S, Out>
  constexpr auto append_kept(I first, const S last, Out &out, Keep keep) -> void {
    using diff_t = iter_difference_t<I>;
    constexpr auto block = diff_t{256};
    iter_value_t<I> buffer[block];
    while (first != last) {
      // Not "0uz", which makes MSVC crash (C1001) in the views that call this.
      auto kept = std::size_t{0};
      const auto stop = first + std::min(static_cast<diff_t>(last - first), block);
      for (; first != stop; ++first) {
        const bool matches = keep(*first);
        buffer[kept] = *first;
        kept += matches;
      }
      const auto *const data = std::data(buffer);
      out.insert(out.end(), data, data + kept);
    }
  }

  /// Tests a block of elements at a time, so that ones that are kept or dropped
  /// as a whole can be copied or skipped in one go.
  template <typename I, typename S, typename Out, typename Keep>
  requires block_appendable_iters<I, S, Out> and block_testable_elements<I>
  constexpr auto append_kept(I first, const S last, Out &out, Keep keep) -> void {
    using diff_t = iter_difference_t<I>;
    constexpr auto capacity = diff_t{256};
    iter_value_t<I> buffer GENEX_INDETERMINATE[capacity];
    auto size = diff_t{0};
    const auto flush = [&] -> void {
      const auto *const data = std::data(buffer);
      out.insert(out.end(), data, data + size);
      size = 0;
    };

    const auto test = [&](const I it) -> bool { return keep(*it); };
    for (; last - first >= test_block_size; first += test_block_size) {
      if (capacity - size < test_block_size) { flush(); }
      auto *const dest = std::data(buffer) + size;
      size += copy_kept_block(first, dest, test) - dest;
    }

    if (capacity - size < test_block_size) { flush(); }
    for (; first != last; ++first) {
      const bool kept = keep(*first);
      buffer[size] = *first;
      size += kept;
    }
    flush();
  }
}
