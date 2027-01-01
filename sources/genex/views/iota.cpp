module;
#include <genex/detail/macros.hpp>

export module genex.views.iota;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.distance;
import std;

namespace genex::views::detail::concepts {
  template <typename Int>
  concept iotable_value =
    std::weakly_incrementable<Int>;
}

namespace genex::views::detail::impl {
  template <typename Int>
  requires concepts::iotable_value<Int>
  struct iota_iterator : genex::detail::iterator_ops<iota_iterator<Int>> {
    Int lo;
    Int hi;
    Int step;
    Int it;

    using value_type = Int;
    using reference = Int;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::random_access_iterator_tag;
    using iterator_concept = iterator_category;

    using pointer = void;

    GENEX_INLINE constexpr iota_iterator() = default;

    GENEX_INLINE constexpr iota_iterator(
      const Int lo, const Int hi, const Int step) :
      lo(lo), hi(hi), step(step), it(lo) {
    }

    GENEX_INLINE constexpr auto next() -> void {
      it += step;
    }

    GENEX_INLINE constexpr auto prev() -> void {
      it -= step;
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return it;
    }

    GENEX_INLINE constexpr auto advance_by(
      const difference_type n) -> void requires std::integral<Int> {
      it = static_cast<Int>(static_cast<difference_type>(it)
        + n * static_cast<difference_type>(step));
    }

    GENEX_INLINE constexpr auto distance_to(
      const iota_iterator &that) const -> difference_type
      requires std::integral<Int> {
      return (
          static_cast<difference_type>(that.it) -
          static_cast<difference_type>(it)) /
        static_cast<difference_type>(step);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const iota_iterator &self, const iota_iterator &that) -> bool {
      return self.it == that.it or (self.it >= self.hi and that.it >= that.hi);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const iota_iterator &self, const iota_iterator &that) -> bool
      requires std::integral<Int> {
      return self.it == that.it;
    }
  };

  template <typename Int>
  requires concepts::iotable_value<Int>
  struct iota_view : view_base {
    Int lo;
    Int hi;
    Int step;

    GENEX_INLINE constexpr iota_view(
      const Int lo, const Int hi, const Int step) noexcept(
      SAFE_CTOR(Int, const Int&))
      : lo(lo), hi(hi), step(step) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return iota_iterator<Int>(lo, hi, step);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return iota_iterator<Int>(hi, hi, step);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::integral<Int> {
      const auto last = static_cast<Int>(static_cast<std::ptrdiff_t>(
        static_cast<std::size_t>(lo) + size() * static_cast<std::size_t>(step)));
      return iota_iterator<Int>(last, last, step);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const -> std::size_t
      requires std::integral<Int> {
      // Unsigned, as the distance between two values can be too big for "Int".
      if (step <= 0 or hi <= lo) { return 0; }
      const auto span = static_cast<std::size_t>(hi) - static_cast<std::size_t>(lo);
      return (span - 1) / static_cast<std::size_t>(step) + 1;
    }
  };
}

namespace genex::views {
  struct iota_fn : pipe_closure {
    template <typename Int>
    requires detail::concepts::iotable_value<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int lo, const Int hi, const Int step = 1) const noexcept(
      SAFE_CTOR(detail::impl::iota_view<Int>, Int, Int, Int) and
      SAFE_MOVE(Int)) {
      return detail::impl::iota_view(lo, hi, step);
    }

    template <typename Int>
    requires detail::concepts::iotable_value<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int hi) const noexcept(
      SAFE_CTOR(detail::impl::iota_view<Int>, Int, Int, Int) and
      SAFE_MOVE(Int)) {
      return detail::impl::iota_view(
        static_cast<Int>(0), hi, static_cast<Int>(1));
    }

    template <typename Int>
    requires detail::concepts::iotable_value<Int>
      and std::numeric_limits<Int>::is_specialized
    [[nodiscard]] GENEX_INLINE constexpr auto operator()() const noexcept(
      SAFE_CTOR(detail::impl::iota_view<Int>, Int, Int, Int) and
      SAFE_MOVE(Int)) {
      return detail::impl::iota_view(
        static_cast<Int>(0), std::numeric_limits<Int>::max(), static_cast<Int>(1));
    }
  };

  export inline constexpr iota_fn iota{};
}
