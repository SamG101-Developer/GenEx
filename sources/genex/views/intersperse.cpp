module;
#include <genex/detail/macros.hpp>

export module genex.views.intersperse;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.meta;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S, typename New>
  concept interspersable_iters =
    std::forward_iterator<I> and
    std::sentinel_for<S, I> and
    std::constructible_from<New, iter_value_t<I>> and
    std::common_with<iter_value_t<I>, New> and
    std::copy_constructible<New>;

  template <typename Rng, typename New>
  concept interspersable_range =
    non_dangling_range<Rng> and
    forward_range<Rng> and
    interspersable_iters<iterator_t<Rng>, sentinel_t<Rng>, New>;

  template <typename I, typename S, typename Out>
  concept intersperse_appendable_iters =
    overwritable_with<Out, iter_reference_t<I>> and
    requires(I it, S st) { iterators::distance(it, st); };
}

namespace genex::views::detail::impl {
  struct intersperse_sentinel {};

  template <typename I, typename S, typename New>
  requires concepts::interspersable_iters<I, S, New>
  struct intersperse_iterator :
    genex::detail::iterator_ops<intersperse_iterator<I, S, New>> {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS New new_value;
    bool yield_new = false;

    // The separator is held here, so a reference to it would dangle as soon as
    // a temporary iterator was dereferenced: this always returns by value.
    using value_type = iter_value_t<I>;
    using reference = std::remove_cvref_t<
      decltype(false ? std::declval<const New&>() : *std::declval<const I&>())>;
    using difference_type = iter_difference_t<I>;
    using iterator_concept = std::conditional_t<
      std::bidirectional_iterator<I>,
      std::bidirectional_iterator_tag,
      iter_strength_t<I>>;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr intersperse_iterator() = default;

    GENEX_INLINE constexpr intersperse_iterator(
      I first, S last, New new_val) :
      it(std::move(first)), st(std::move(last)),
      new_value(std::move(new_val)) {
    }

    GENEX_INLINE constexpr auto next() -> void {
      if (yield_new) {
        yield_new = false;
        ++it;
      }
      else {
        auto peek = it;
        ++peek;
        if (peek == st) { it = std::move(peek); }
        else { yield_new = true; }
      }
    }

    GENEX_INLINE constexpr auto prev() -> void
    requires std::bidirectional_iterator<decltype(it)> {
      if (yield_new) {
        yield_new = false;
        return;
      }
      // Backing out of the end lands on the last element, which owes no
      // separator; every other element is preceded by one.
      const auto from_end = it == st;
      --it;
      yield_new = not from_end;
    }

    GENEX_INLINE constexpr auto deref() const -> reference {
      return yield_new ? new_value : *it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const intersperse_iterator &self,
      const intersperse_iterator &that) -> bool {
      return self.it == that.it and self.yield_new == that.yield_new;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const intersperse_iterator &self,
      intersperse_sentinel) -> bool {
      return self.it == self.st;
    }
  };

  template <typename I, typename S, typename New>
  requires concepts::interspersable_iters<I, S, New>
  struct intersperse_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS New new_value;

    GENEX_INLINE constexpr intersperse_view(
      I first, S last, New new_val) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(New)) :
      it(std::move(first)), st(std::move(last)),
      new_value(std::move(new_val)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return intersperse_iterator(it, st, new_value);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return intersperse_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::same_as<I, S> and std::bidirectional_iterator<I> {
      return intersperse_iterator(st, st, new_value);
    }

    template <typename Out>
    requires concepts::intersperse_appendable_iters<I, S, Out>
    constexpr auto append_to(Out &out) const -> void {
      const auto count = static_cast<std::size_t>(iterators::distance(it, st));
      if (count == 0) { return; }
      out.resize(2 * count - 1);

      auto cur = it;
      auto *dst = out.data();
      const auto sep = static_cast<iter_value_t<I>>(new_value);
      for (auto i = std::size_t{0}; i + 1 < count; ++i) {
        dst[2 * i] = *cur;
        dst[2 * i + 1] = sep;
        ++cur;
      }
      dst[2 * count - 2] = *cur;
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const
      requires requires { iterators::distance(it, st); } {
      return std::max(0z, iterators::distance(it, st) * 2 - 1);
    }
  };
}

namespace genex::views {
  struct intersperse_fn : pipe_closure {
    template <typename I, typename S, typename New>
    requires detail::concepts::interspersable_iters<I, S, New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, New sep) const noexcept(
      SAFE_IMPL_CTOR(intersperse_view, I, S, New) and
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(New)) {
      return detail::impl::intersperse_view(
        std::move(first), std::move(last), std::move(sep));
    }

    template <typename Rng, typename New>
    requires detail::concepts::interspersable_range<Rng, New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, New sep) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(intersperse_view, iterator_t<Rng>, sentinel_t<Rng>, New) and
      SAFE_MOVE(New)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::intersperse_view(
        std::move(first), std::move(last), std::move(sep));
    }

    template <typename New>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(New sep) const noexcept(
      SAFE_CTOR(intersperse_fn) and SAFE_MOVE(New)) {
      return meta::bind_back(
        intersperse_fn{}, std::move(sep));
    }
  };

  export inline constexpr intersperse_fn intersperse{};
}
