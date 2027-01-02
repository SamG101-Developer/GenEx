module;
#include <genex/detail/macros.hpp>

export module genex.views.join_with;
export import genex.pipe;
import genex.concepts;
import genex.detail.inner_range;
import genex.detail.iterator_ops;
import genex.detail.reachable_end;
import genex.iterators.access;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.meta;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S, typename New>
  concept joinable_with_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    input_range<genex::detail::inner_range_t<I>> and
    std::convertible_to<New, range_value_t<genex::detail::inner_range_t<I>>> and
    std::copy_constructible<New>;

  template <typename Rng, typename New>
  concept joinable_with_range =
    non_dangling_range<Rng> and
    forward_range<Rng> and
    joinable_with_iters<iterator_t<Rng>, sentinel_t<Rng>, New>;

  /// Whether an inner range can be gone back into, from its end. They have to
  /// outlast the iterator, as it gets them again to see where they start.
  template <typename I>
  concept bidirectionally_joinable_with_iter =
    std::bidirectional_iterator<I> and
    not genex::detail::inner_range_holder<I>::owns and
    std::bidirectional_iterator<iterator_t<genex::detail::inner_range_t<I>>> and
    std::convertible_to<
      sentinel_t<genex::detail::inner_range_t<I>>, iterator_t<genex::detail::inner_range_t<I>>>;
}

namespace genex::views::detail::impl {
  struct join_with_sentinel {};

  template <typename I, typename S, typename New>
  requires concepts::joinable_with_iters<I, S, New>
  struct join_with_iterator :
    genex::detail::iterator_ops<join_with_iterator<I, S, New>> {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS New new_value;
    bool use_new = false;
    GENEX_NO_UNIQUE_ADDRESS genex::detail::inner_range_holder<I> holder;
    iterator_t<genex::detail::inner_range_t<I>> inner_it;
    GENEX_NO_UNIQUE_ADDRESS sentinel_t<genex::detail::inner_range_t<I>> inner_st;

    using value_type = range_value_t<genex::detail::inner_range_t<I>>;
    // The separator is held here, so a reference to it would dangle as soon as
    // a temporary iterator was dereferenced: this always returns by value.
    using reference = std::remove_cvref_t<std::common_reference_t<
      range_reference_t<genex::detail::inner_range_t<I>>, const New&>>;
    using difference_type = iter_difference_t<I>;
    using iterator_concept = std::conditional_t<
      concepts::bidirectionally_joinable_with_iter<I>, std::bidirectional_iterator_tag, std::conditional_t<
      not genex::detail::inner_range_holder<I>::owns and
        std::forward_iterator<iterator_t<genex::detail::inner_range_t<I>>>,
      std::forward_iterator_tag, std::input_iterator_tag>>;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr join_with_iterator() = default;

    GENEX_INLINE constexpr join_with_iterator(
      I first, S last, New new_val) :
      it(std::move(first)), st(std::move(last)), new_value(std::move(new_val)) {
      fwd_to_valid();
    }

    GENEX_INLINE constexpr auto next() -> void {
      if (use_new) {
        use_new = false;
        ++it;
        fwd_to_valid();
        return;
      }
      ++inner_it;
      if (inner_it == inner_st) {
        use_new = true;
      }
    }

    GENEX_INLINE constexpr auto prev() -> void
    requires concepts::bidirectionally_joinable_with_iter<I> {
      if (use_new) {
        use_new = false;
        --inner_it;
        return;
      }
      if (it == st or is_at_inner_start()) {
        back_to_valid();
        return;
      }
      --inner_it;
    }

    GENEX_INLINE constexpr auto deref() const -> reference {
      GENEX_ASSERT(it != st);
      GENEX_ASSERT(inner_it != inner_st or use_new);
      if (use_new) { return static_cast<reference>(new_value); }
      return static_cast<reference>(*inner_it);
    }

    /// Going forwards can stop after the last range's elements, where a separator
    /// would be, but the end that's gone back from is past all of the ranges.
    /// They're the same position, even though their members are different.
    GENEX_INLINE friend constexpr auto operator==(
      const join_with_iterator &self, const join_with_iterator &that) -> bool
    requires std::equality_comparable<iterator_t<genex::detail::inner_range_t<I>>> {
      if (self.it == that.it) {
        return self.use_new == that.use_new and self.inner_it == that.inner_it;
      }
      return self == join_with_sentinel() and that == join_with_sentinel();
    }

    GENEX_INLINE friend constexpr auto operator==(
      const join_with_iterator &self, join_with_sentinel) -> bool {
      if (self.it == self.st) { return true; }

      if (self.use_new) {
        auto next_it = self.it;
        ++next_it;
        return next_it == self.st;
      }

      return false;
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

    GENEX_INLINE constexpr auto is_at_inner_start() -> bool {
      auto &&inner = holder.load(it);
      return inner_it == iterators::begin(inner);
    }

    GENEX_INLINE constexpr auto load_inner_end() -> void {
      auto &&inner = holder.load(it);
      inner_st = iterators::end(inner);
      inner_it = inner_st;
    }

    /// Goes back into the ranges before this one, from the start of this one or
    /// from the end. That's onto a separator, unless it's from the end and the
    /// last range has elements, as it has no separator after it. The first
    /// element is always in a range that isn't empty, so this can't go past it.
    constexpr auto back_to_valid() -> void
    requires concepts::bidirectionally_joinable_with_iter<I> {
      use_new = it != st;
      --it;
      load_inner_end();
      while (is_at_inner_start()) {
        use_new = true;
        --it;
        load_inner_end();
      }
      if (not use_new) { --inner_it; }
    }
  };

  template <typename I, typename S, typename New>
  requires concepts::joinable_with_iters<I, S, New>
  struct join_with_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS New new_value;

    GENEX_INLINE constexpr join_with_view(
      I first, S last, New new_val) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(New)) :
      it(std::move(first)), st(std::move(last)), new_value(std::move(new_val)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return join_with_iterator(it, st, new_value);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return join_with_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::convertible_to<S, I>
      and std::bidirectional_iterator<join_with_iterator<I, S, New>> {
      return genex::detail::reachable_end(
        join_with_iterator<I, S, New>(st, st, new_value), join_with_sentinel());
    }

    [[nodiscard]] constexpr auto size() const
      requires std::forward_iterator<I> and
      requires { iterators::distance(it, st); } {
      // Empty ranges are skipped, along with the separator they'd have had, and
      // the last range has none after it.
      auto total_size = 0z;
      auto last_is_empty = true;
      for (auto cur = it; cur != st; ++cur) {
        auto &&inner = *cur;
        const auto inner_size = iterators::distance(
          iterators::begin(inner), iterators::end(inner));
        last_is_empty = inner_size == 0;
        if (not last_is_empty) { total_size += inner_size + 1z; }
      }
      return last_is_empty ? total_size : total_size - 1z;
    }
  };
}

namespace genex::views {
  struct join_with_fn : pipe_closure {
    template <typename I, typename S, typename New>
    requires detail::concepts::joinable_with_iters<I, S, New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, New new_value) const noexcept(
      SAFE_IMPL_CTOR(join_with_view, I, S, New) and
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(New)) {
      return detail::impl::join_with_view(
        std::move(first), std::move(last), std::move(new_value));
    }

    template <typename Rng, typename New>
    requires detail::concepts::joinable_with_range<Rng, New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, New new_value) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(join_with_view, iterator_t<Rng>, sentinel_t<Rng>, New) and
      SAFE_MOVE(New)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::join_with_view(
        std::move(first), std::move(last), std::move(new_value));
    }

    template <typename New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      New new_value) const noexcept(
      SAFE_CTOR(join_with_fn) and SAFE_MOVE(New)) {
      return meta::bind_back(join_with_fn{}, std::move(new_value));
    }
  };

  export inline constexpr join_with_fn join_with{};
}
