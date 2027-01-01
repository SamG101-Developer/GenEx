export module genex.detail.select_impl;
import genex.concepts;
import genex.detail.first_index;
import genex.detail.partition_impl;
import genex.detail.projected_less;
import genex.detail.sort_impl;
import genex.iterators.iter_swap;
import std;

namespace genex::algorithms::detail {
  /// Whether "less" only compares numbers in memory, so that it can't be noticed
  /// if more of them are compared than are needed.
  template <typename I, typename Less>
  inline constexpr auto block_selectable = false;

  template <typename I, typename Comp, typename Proj>
  inline constexpr auto block_selectable<I, genex::detail::projected_less<Comp, Proj>> =
    genex::detail::block_comparable_iters<I, I, Comp, Proj>;
}

export namespace genex::algorithms::detail {
  /// The quicksort from "sort_impl", but only going into the side that has "nth"
  /// in it, which makes it linear on average. A heap sort takes over after too
  /// many uneven partitions, so it's never worse than O(n log n).
  template <bool Branchless, typename I, typename Less>
  constexpr auto quickselect(
    I first, const I nth, I last, Less &less, int bad_partitions_allowed) -> void {
    auto leftmost = true;
    while (true) {
      const auto count = last - first;
      if constexpr (Branchless) {
        if not consteval {
          if (count <= small_sort_limit) { return small_sort(first, last, less); }
        }
      }
      if (count < insertion_sort_limit) { return insertion_sort(first, last, less); }

      choose_pivot(first, last, less);
      if (not leftmost and not less(*(first - 1), *first)) {
        const auto last_equal = partition_left<Branchless>(first, last, less);
        if (nth <= last_equal) { return; }
        first = last_equal + 1;
        continue;
      }

      const auto pivot = partition_right<Branchless>(first, last, less).pivot;
      if (nth == pivot) { return; }
      const auto remaining = nth < pivot ? pivot - first : last - (pivot + 1);
      const auto uneven = remaining > count - count / 8;
      if (uneven and --bad_partitions_allowed == 0) { return heap_sort(first, last, less); }

      if (nth < pivot) { last = pivot; }
      else {
        first = pivot + 1;
        leftmost = false;
      }
      if (uneven) { break_patterns(first, last); }
    }
  }

  /// Puts the element that belongs at "nth" there, with nothing after it that
  /// should be before it, and nothing before it that should be after it.
  template <typename I, typename Less>
  constexpr auto select_any(const I first, const I nth, const I last, Less &less) -> void {
    if (nth == last) { return; }
    const auto bits = static_cast<int>(
      std::bit_width(static_cast<std::make_unsigned_t<iter_difference_t<I>>>(last - first)));

    if constexpr (cheap_elements<I>) {
      if (not looks_ordered(first, last, less)) {
        return quickselect<true>(first, nth, last, less, bits);
      }
    }
    quickselect<false>(first, nth, last, less, bits);
  }

  /// Swaps the lowest elements into the front, by keeping those as a heap with the
  /// highest at the top. Once it has seen a few elements, most of the rest only
  /// need comparing to that one.
  template <typename I, typename Less>
  constexpr auto heap_select(const I first, const I middle, const I last, Less &less) -> void {
    const auto count = middle - first;
    for (auto start = count / 2; start > 0; --start) { sift_down(first, count, start - 1, less); }
    for (auto current = middle; current != last; ++current) {
      if constexpr (block_selectable<I, Less>) {
        const auto highest = *first;
        current += genex::detail::first_index_by_block<iter_value_t<I>>(
          last - current, [&](const iter_difference_t<I> i) -> bool { return less(current[i], highest); });
        if (current == last) { return; }
      }
      else if (not less(*current, *first)) { continue; }
      iterators::iter_swap(current, first);
      sift_down(first, count, iter_difference_t<I>{0}, less);
    }
  }

  /// How small a share of a range has to be wanted for a heap to find it faster.
  inline constexpr auto heap_select_share = 64;

  template <typename I, typename Less>
  constexpr auto partial_sort_any(const I first, const I middle, const I last, Less &less) -> void {
    if (first == middle) { return; }
    if (middle - first <= (last - first) / heap_select_share) { heap_select(first, middle, last, less); }
    else { select_any(first, middle, last, less); }
    sort_any(first, middle, less);
  }
}
