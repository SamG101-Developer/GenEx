module;
#include <genex/detail/macros.hpp>

export module genex.views.chunk;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.detail.step_count;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.iterators.next;
import genex.meta;
import genex.subrange;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S, typename Int>
  concept chunkable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    std::integral<Int>;

  template <typename Rng, typename Int>
  concept chunkable_range =
    non_dangling_range<Rng> and
    forward_range<Rng> and
    chunkable_iters<iterator_t<Rng>, sentinel_t<Rng>, Int>;

  /// Whether any position can be worked out from its index alone.
  template <typename I, typename S, typename Int>
  concept randomly_chunkable_iters =
    chunkable_iters<I, S, Int> and
    std::random_access_iterator<I> and
    std::sized_sentinel_for<S, I>;
}

namespace genex::views::detail::impl {
  struct chunk_sentinel {};

  template <typename I, typename S, typename Int>
  requires concepts::chunkable_iters<I, S, Int>
  struct chunk_iterator : genex::detail::iterator_ops<chunk_iterator<I, S, Int>> {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    Int chunk_size;

    using value_type = genex::subrange<I>;
    using reference = genex::subrange<I>;
    using difference_type = iter_difference_t<I>;
    using iterator_category = std::forward_iterator_tag;
    using iterator_concept = iterator_category;

    GENEX_INLINE constexpr chunk_iterator() = default;

    GENEX_INLINE constexpr chunk_iterator(I first, S last, Int size) :
      it(std::move(first)), st(std::move(last)), chunk_size(size) {
    }

    GENEX_INLINE constexpr auto next() -> void {
      it = iterators::next(
        it, static_cast<iter_difference_t<I>>(chunk_size), st);
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      auto end_it = it;
      for (Int i = 0; i < chunk_size and end_it != st; ++i) { ++end_it; }
      return genex::subrange(it, end_it);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const chunk_iterator &self,
      const chunk_iterator &that) -> bool {
      return self.it == that.it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const chunk_iterator &self,
      chunk_sentinel) -> bool {
      return self.it == self.st;
    }
  };

  /// Stepping by an offset keeps each chunk independent of the last, where
  /// clamping an iterator to the end ties them together with a conditional
  /// move. It's always a whole number of chunks, even at the end, which can be
  /// past the last element.
  template <typename I, typename S, typename Int>
  requires concepts::randomly_chunkable_iters<I, S, Int>
  struct chunk_iterator<I, S, Int> :
    genex::detail::iterator_ops<chunk_iterator<I, S, Int>> {
    I it;
    iter_difference_t<I> offset;
    iter_difference_t<I> total;
    iter_difference_t<I> chunk_size;

    using value_type = genex::subrange<I>;
    using reference = genex::subrange<I>;
    using difference_type = iter_difference_t<I>;
    using iterator_concept = std::random_access_iterator_tag;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr chunk_iterator() = default;

    GENEX_INLINE constexpr chunk_iterator(
      I first, S last, Int size, const difference_type index = 0) :
      it(std::move(first)), offset(0), total(last - it),
      chunk_size(genex::detail::bounded_step(total, size)) {
      advance_by(index);
    }

    GENEX_INLINE constexpr auto next() -> void {
      offset += chunk_size;
    }

    GENEX_INLINE constexpr auto prev() -> void {
      offset -= chunk_size;
    }

    GENEX_INLINE constexpr auto advance_by(const difference_type n) -> void {
      offset += n * chunk_size;
    }

    GENEX_INLINE constexpr auto distance_to(
      const chunk_iterator &that) const -> difference_type {
      return (that.offset - offset) / chunk_size;
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return genex::subrange(
        it + offset, it + std::min(offset + chunk_size, total));
    }

    GENEX_INLINE friend constexpr auto operator==(
      const chunk_iterator &self, const chunk_iterator &that) -> bool {
      return self.offset == that.offset;
    }

    GENEX_INLINE friend constexpr auto operator<=>(
      const chunk_iterator &self, const chunk_iterator &that) {
      return self.offset <=> that.offset;
    }
  };

  template <typename I, typename S, typename Int>
  requires concepts::chunkable_iters<I, S, Int>
  struct chunk_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    Int chunk_size;

    GENEX_INLINE constexpr chunk_view(
      I first, S last, Int size) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_CTOR(Int, Int&)) :
      it(std::move(first)), st(std::move(last)), chunk_size(size) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return chunk_iterator<I, S, Int>(it, st, chunk_size);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires concepts::randomly_chunkable_iters<I, S, Int> {
      return chunk_iterator<I, S, Int>(it, st, chunk_size, size());
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return chunk_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const
      requires requires { iterators::distance(it, st); } {
      return genex::detail::step_count(
        iterators::distance(it, st), chunk_size);
    }
  };
}

namespace genex::views {
  struct chunk_fn : pipe_closure {
    template <typename I, typename S, typename Int>
    requires detail::concepts::chunkable_iters<I, S, Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, const Int size) const noexcept(
      SAFE_IMPL_CTOR(chunk_view, I, S, Int) and
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(Int)) {
      GENEX_ASSERT(size > 0);
      return detail::impl::chunk_view(std::move(first), std::move(last), size);
    }

    template <typename Rng, typename Int>
    requires detail::concepts::chunkable_range<Rng, Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, const Int size) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(chunk_view, iterator_t<Rng>, sentinel_t<Rng>, Int) and
      SAFE_MOVE(Int)) {
      GENEX_ASSERT(size > 0);
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::chunk_view(std::move(first), std::move(last), size);
    }

    template <typename Int>
    requires std::integral<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int n) const noexcept(
      SAFE_CTOR(chunk_fn) and SAFE_MOVE(Int)) {
      GENEX_ASSERT(n > 0);
      return meta::bind_back(chunk_fn{}, n);
    }
  };

  export inline constexpr chunk_fn chunk{};
}
