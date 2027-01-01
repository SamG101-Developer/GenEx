module;
#include <genex/detail/macros.hpp>

export module genex.actions.pop_back;
export import genex.pipe;
import genex.actions.erase;
import genex.concepts;
import genex.iterators.access;
import genex.iterators.prev;

namespace genex::actions::detail::concepts {
  template <typename Rng>
  concept back_poppable_range =
    input_range<Rng>;

  template <typename Rng>
  concept back_poppable_select_pop_back =
    back_poppable_range<Rng> and
    has_member_pop_back<Rng>;

  template <typename Rng>
  concept back_poppable_select_erase =
    bidirectional_range<Rng> and
    back_poppable_range<Rng> and
    has_member_erase<Rng> and
    not back_poppable_select_pop_back<Rng>;
}

namespace genex::actions {
  struct pop_back_fn : pipe_closure {
    template <typename Rng>
    requires detail::concepts::back_poppable_select_pop_back<Rng>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng) const noexcept(
      SAFE_NOEX(rng.pop_back())) -> decltype(auto) {
      return rng.pop_back();
    }

    template <typename Rng>
    requires detail::concepts::back_poppable_select_erase<Rng>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng) const -> decltype(auto) {
      return actions::erase(rng, iterators::prev(iterators::end(rng)));
    }
  };

  export inline constexpr pop_back_fn pop_back{};
}
