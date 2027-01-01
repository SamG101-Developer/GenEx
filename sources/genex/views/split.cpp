module;
#include <genex/detail/macros.hpp>

export module genex.views.split;
export import genex.pipe;
import genex.algorithms.find;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.detail.libc_scan;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import genex.subrange;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S, typename E>
  concept splittable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    indirect_equivalence_relation<operations::eq, I, std::remove_cvref_t<E> const*> and
    std::copy_constructible<E>;

  template <typename Rng, typename E>
  concept splittable_range =
    non_dangling_range<Rng> and
    forward_range<Rng> and
    splittable_iters<iterator_t<Rng>, sentinel_t<Rng>, E>;

  /// Whether separators can be counted several at a time.
  template <typename I, typename S, typename E>
  concept block_countable_iters =
    splittable_iters<I, S, E> and
    genex::detail::libc_scannable_iters<I, S, iter_value_t<I>> and
    std::is_arithmetic_v<iter_value_t<I>> and
    std::is_arithmetic_v<E>;
}

namespace genex::views::detail::impl {
  struct split_sentinel {};

  template <typename I, typename S, typename E>
  requires detail::concepts::splittable_iters<I, S, E>
  struct split_iterator : genex::detail::iterator_ops<split_iterator<I, S, E>> {
    I it;
    I field_end;
    GENEX_NO_UNIQUE_ADDRESS S st;
    E elem;

    using value_type = genex::subrange<I>;
    using reference = genex::subrange<I>;
    using difference_type = iter_difference_t<I>;
    using iterator_category = std::forward_iterator_tag;
    using iterator_concept = iterator_category;

    GENEX_INLINE constexpr split_iterator() = default;

    GENEX_INLINE constexpr split_iterator(I first, S last, E e) :
      it(std::move(first)), st(std::move(last)), elem(std::move(e)) {
      seek_field_end();
    }

    GENEX_INLINE constexpr auto next() -> void {
      it = field_end;
      if (it != st) { ++it; }
      seek_field_end();
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return genex::subrange(it, field_end);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const split_iterator &self, const split_iterator &that) -> bool {
      return self.it == that.it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const split_iterator &self, split_sentinel) -> bool {
      return self.it == self.st;
    }

  private:
    /// This goes to libc where it can, even for short fields. There, the call
    /// costs about as much as mispredicting where a loop would have stopped.
    constexpr auto seek_field_end() -> void {
      field_end = genex::find(it, st, elem);
    }
  };

  /// How many fields there are. Every separator ends one, and so does the end
  /// of the range, unless there's nothing after the last separator.
  template <typename I, typename S, typename E>
  constexpr auto count_fields(I first, const S last, const E &elem) -> std::ptrdiff_t {
    auto fields = 0z;
    auto in_field = false;
    for (; first != last; ++first) {
      in_field = not operations::eq{}(*first, elem);
      if (not in_field) { ++fields; }
    }
    return in_field ? fields + 1z : fields;
  }

  /// Counting in something as small as a byte lets more elements be compared
  /// at once, so it's done a block at a time to stop that overflowing.
  template <typename I, typename S, typename E>
  requires concepts::block_countable_iters<I, S, E>
  constexpr auto count_fields(I first, const S last, const E &elem) -> std::ptrdiff_t {
    using count_t = std::conditional_t<
      sizeof(iter_value_t<I>) == 1, std::uint8_t, std::uint32_t>;
    constexpr auto block = iter_difference_t<I>(255);

    if (first == last) { return 0z; }
    const auto value = elem;
    auto fields = 0z;
    while (first != last) {
      auto count = count_t(0);
      const auto stop = first + std::min(
        static_cast<iter_difference_t<I>>(last - first), block);
      for (; first != stop; ++first) {
        count += static_cast<count_t>(*first == value);
      }
      fields += count;
    }
    return *(first - 1) == value ? fields : fields + 1z;
  }

  template <typename I, typename S, typename E>
  requires detail::concepts::splittable_iters<I, S, E>
  struct split_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    E elem;

    GENEX_INLINE constexpr split_view(I first, S last, E e) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(E)) :
      it(std::move(first)), st(std::move(last)), elem(std::move(e)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return split_iterator(it, st, elem);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return split_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const
      requires requires { iterators::distance(it, st); } {
      return count_fields(it, st, elem);
    }
  };
}

namespace genex::views {
  struct split_fn : pipe_closure {
    template <typename I, typename S, typename E>
    requires detail::concepts::splittable_iters<I, S, E>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, E elem) const noexcept(
      SAFE_IMPL_CTOR(split_view, I, S, E) and
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(E)) {
      return detail::impl::split_view(
        std::move(first), std::move(last), std::move(elem));
    }

    template <typename Rng, typename E>
    requires detail::concepts::splittable_range<Rng, E>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, E elem) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(split_view, iterator_t<Rng>, sentinel_t<Rng>, E) and
      SAFE_MOVE(E)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::split_view(
        std::move(first), std::move(last), std::move(elem));
    }

    template <typename E>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      E elem) const noexcept(
      SAFE_CTOR(split_fn) and SAFE_MOVE(E)) {
      return meta::bind_back(split_fn{}, std::move(elem));
    }
  };

  export inline constexpr split_fn split{};
}
