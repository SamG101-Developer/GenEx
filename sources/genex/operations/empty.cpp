module;
#include <genex/detail/macros.hpp>

export module genex.operations.empty;
import genex.concepts;
import genex.iterators.access;

namespace genex::operations::detail::concepts {
  template <typename Rng>
  concept emptyable_range =
    range<Rng>;

  template <typename Rng>
  concept emptyable_select_empty =
    emptyable_range<Rng> and
    has_member_empty<Rng>;

  template <typename Rng>
  concept emptyable_select_iters =
    emptyable_range<Rng> and
    not has_member_empty<Rng>;
}

namespace genex::operations {
  struct empty_fn {
    template <typename Rng>
    requires detail::concepts::emptyable_select_empty<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&r) const noexcept(
      SAFE_NOEX(static_cast<bool>(r.empty()))) -> bool {
      return r.empty();
    }

    template <typename Rng>
    requires detail::concepts::emptyable_select_iters<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng) const noexcept(
      SAFE_NOEX(static_cast<bool>(iterators::begin(rng) == iterators::end(rng)))) -> bool {
      return iterators::begin(rng) == iterators::end(rng);
    }
  };

  export inline constexpr empty_fn empty{};
}
