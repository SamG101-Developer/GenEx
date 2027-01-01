module;
#include <genex/detail/macros.hpp>

export module genex.views.join;
export import genex.pipe;
import genex.concepts;
import genex.detail.inner_range;
import genex.detail.iterator_ops;
import genex.detail.reachable_end;
import genex.iterators.access;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S>
  concept joinable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    input_range<genex::detail::inner_range_t<I>>;

  template <typename Rng>
  concept joinable_range =
    non_dangling_range<Rng> and
    input_range<Rng> and
    joinable_iters<iterator_t<Rng>, sentinel_t<Rng>>;

  /// Whether an inner range can be gone back into, from its end. They have to
  /// outlast the iterator, as it gets them again to see where they start.
  template <typename I>
  concept bidirectionally_joinable_iter =
    std::bidirectional_iterator<I> and
    std::is_reference_v<iter_reference_t<I>> and
    std::bidirectional_iterator<iterator_t<genex::detail::inner_range_t<I>>> and
    std::convertible_to<
      sentinel_t<genex::detail::inner_range_t<I>>, iterator_t<genex::detail::inner_range_t<I>>>;

  /// Whether the inner ranges can be copied into "Out" as blocks of memory. It
  /// has to be cheap elements, as copying anything else takes long enough that
  /// adding them together saves nothing.
  template <typename I, typename S, typename Out>
  concept join_appendable_iters =
    joinable_iters<I, S> and
    std::forward_iterator<I> and
    std::contiguous_iterator<iterator_t<genex::detail::inner_range_t<I>>> and
    std::sized_sentinel_for<
      sentinel_t<genex::detail::inner_range_t<I>>, iterator_t<genex::detail::inner_range_t<I>>> and
    std::is_trivially_copyable_v<range_value_t<genex::detail::inner_range_t<I>>> and
    std::same_as<typename Out::value_type, range_value_t<genex::detail::inner_range_t<I>>> and
    has_member_reserve<Out> and
    has_member_push_back<Out> and
    requires(Out &out, const range_value_t<genex::detail::inner_range_t<I>> *p) {
      out.insert(out.end(), p, p);
    };
}

namespace genex::views::detail::impl {
  struct join_sentinel {};

  template <typename I, typename S>
  requires concepts::joinable_iters<I, S>
  struct join_iterator : genex::detail::iterator_ops<join_iterator<I, S>> {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS genex::detail::inner_range_holder<I> holder;
    iterator_t<genex::detail::inner_range_t<I>> inner_it;
    GENEX_NO_UNIQUE_ADDRESS sentinel_t<genex::detail::inner_range_t<I>> inner_st;

    using value_type = range_value_t<genex::detail::inner_range_t<I>>;
    using reference = range_reference_t<genex::detail::inner_range_t<I>>;
    using difference_type = iter_difference_t<I>;
    using iterator_concept = std::conditional_t<
      concepts::bidirectionally_joinable_iter<I>, std::bidirectional_iterator_tag, std::conditional_t<
      std::is_reference_v<iter_reference_t<I>> and std::forward_iterator<I> and
        std::forward_iterator<iterator_t<genex::detail::inner_range_t<I>>>,
      std::forward_iterator_tag, std::input_iterator_tag>>;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr join_iterator() = default;

    GENEX_INLINE constexpr join_iterator(I first, S last) :
      it(std::move(first)), st(std::move(last)) {
      fwd_to_valid();
    }

    GENEX_INLINE constexpr auto next() -> void {
      ++inner_it;
      if (inner_it == inner_st) {
        ++it;
        fwd_to_valid();
      }
    }

    GENEX_INLINE constexpr auto prev() -> void
    requires concepts::bidirectionally_joinable_iter<I> {
      if (it == st or inner_it == iterators::begin(*it)) { back_to_valid(); }
      --inner_it;
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      GENEX_ASSERT(it != st);
      GENEX_ASSERT(inner_it != inner_st);
      return *inner_it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const join_iterator &self, const join_iterator &that) -> bool
    requires std::equality_comparable<I>
      and std::equality_comparable<iterator_t<genex::detail::inner_range_t<I>>> {
      return self.it == that.it and self.inner_it == that.inner_it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const join_iterator &self, join_sentinel) -> bool {
      return self.it == self.st;
    }

  private:
    constexpr auto fwd_to_valid() -> void {
      while (it != st) {
        auto &&inner = holder.load(it);
        inner_it = iterators::begin(inner);
        inner_st = iterators::end(inner);
        if (inner_it != inner_st) { return; }
        ++it;
      }
      inner_it = iterator_t<genex::detail::inner_range_t<I>>{};
      inner_st = sentinel_t<genex::detail::inner_range_t<I>>{};
    }

    /// Goes to the end of the closest range before this one with any elements.
    /// The first element is always in a range like that, so this can't go past it.
    constexpr auto back_to_valid() -> void
    requires concepts::bidirectionally_joinable_iter<I> {
      do {
        --it;
        inner_st = iterators::end(*it);
        inner_it = inner_st;
      } while (inner_it == iterators::begin(*it));
    }
  };

  template <typename I, typename S>
  requires concepts::joinable_iters<I, S>
  struct join_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;

    GENEX_INLINE constexpr join_view(I first, S last) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S)) :
      it(std::move(first)), st(std::move(last)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return join_iterator(it, st);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return join_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::convertible_to<S, I>
      and std::bidirectional_iterator<join_iterator<I, S>> {
      return genex::detail::reachable_end(
        join_iterator<I, S>(st, st), join_sentinel());
    }

    /// Long inner ranges are inserted whole. That costs more than it saves for
    /// a few elements, so short ones still have them added one at a time.
    template <typename Out>
    requires concepts::join_appendable_iters<I, S, Out>
    constexpr auto append_to(Out &out) const -> void {
      constexpr auto shortest_insert = 8;
      if constexpr (requires { size(); }) {
        out.reserve(out.size() + static_cast<std::size_t>(size()));
      }
      for (auto cur = it; cur != st; ++cur) {
        auto &&inner = *cur;
        auto first = iterators::begin(inner);
        const auto last = iterators::end(inner);
        if (last - first < shortest_insert) {
          for (; first != last; ++first) { out.push_back(*first); }
        }
        else {
          const auto *const data = std::to_address(first);
          out.insert(out.end(), data, data + (last - first));
        }
      }
    }

    [[nodiscard]] constexpr auto size() const
      requires std::forward_iterator<I> and requires { iterators::distance(it, st); } {
      auto total_size = static_cast<iter_difference_t<I>>(0);
      for (auto cur = it; cur != st; ++cur) {
        auto &&inner = *cur;
        total_size += iterators::distance(iterators::begin(inner), iterators::end(inner));
      }
      return total_size;
    }
  };
}

namespace genex::views {
  struct join_fn : pipe_closure {
    template <typename I, typename S>
    requires detail::concepts::joinable_iters<I, S>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last) const noexcept(
      SAFE_IMPL_CTOR(join_view, I, S) and
      SAFE_MOVE(I) and SAFE_MOVE(S)) {
      return detail::impl::join_view(std::move(first), std::move(last));
    }

    template <typename Rng>
    requires detail::concepts::joinable_range<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(join_view, iterator_t<Rng>, sentinel_t<Rng>)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::join_view(std::move(first), std::move(last));
    }
  };

  export inline constexpr join_fn join{};
}
