module;
#include <genex/detail/macros.hpp>

export module genex.views.move;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S>
  concept movable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    std::movable<iter_value_t<I>>;

  template <typename Rng>
  concept movable_range =
    non_dangling_range<Rng> and
    input_range<Rng> and
    movable_iters<iterator_t<Rng>, sentinel_t<Rng>>;
}

namespace genex::views::detail::impl {
  template <typename S>
  struct move_sentinel {
    GENEX_NO_UNIQUE_ADDRESS S st;
  };

  template <typename I, typename S>
  requires concepts::movable_iters<I, S>
  struct move_iterator : genex::detail::adaptor_ops<move_iterator<I, S>> {
    I it;

    using value_type = iter_value_t<I>;
    // An element that's returned by value is already safe to move from, and a
    // reference to it would dangle.
    using reference = std::conditional_t<
      std::is_reference_v<iter_reference_t<I>>,
      std::remove_reference_t<iter_reference_t<I>>&&, iter_reference_t<I>>;
    using difference_type = iter_difference_t<I>;
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = iterator_category;

    GENEX_INLINE constexpr move_iterator() = default;

    GENEX_INLINE constexpr explicit move_iterator(I first) :
      it(std::move(first)) {
    }

    GENEX_INLINE constexpr auto deref() const -> reference {
      return static_cast<reference>(*it);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const move_iterator &self, const move_sentinel<S> &that) -> bool {
      return self.it == that.st;
    }
  };

  template <typename I, typename S>
  requires concepts::movable_iters<I, S>
  struct move_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;

    GENEX_INLINE constexpr move_view(I first, S last) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S)) :
      it(std::move(first)), st(std::move(last)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return move_iterator<I, S>(it);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return move_sentinel<S>{st};
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::same_as<I, S> {
      return move_iterator<I, S>(st);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const
      requires requires { iterators::distance(it, st); } {
      return iterators::distance(it, st);
    }
  };
}

namespace genex::views {
  struct move_fn : pipe_closure {
    template <typename I, typename S>
    requires detail::concepts::movable_iters<I, S>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last) const noexcept(
      SAFE_IMPL_CTOR(move_view, I, S) and
      SAFE_MOVE(I) and SAFE_MOVE(S)) {
      return detail::impl::move_view(std::move(first), std::move(last));
    }

    template <typename Rng>
    requires detail::concepts::movable_range<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(move_view, iterator_t<Rng>, sentinel_t<Rng>)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::move_view(std::move(first), std::move(last));
    }
  };

  export inline constexpr move_fn move{};
}
