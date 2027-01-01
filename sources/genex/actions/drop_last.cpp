module;
#include <genex/detail/macros.hpp>

export module genex.actions.drop_last;
export import genex.pipe;
import genex.actions.erase;
import genex.concepts;
import genex.detail.before_end;
import genex.iterators.access;
import genex.meta;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename Int>
  concept droppable_last_range =
    forward_range<Rng> and
    has_member_erase<Rng> and
    std::integral<Int>;
}

namespace genex::actions {
  struct drop_last_fn : pipe_closure {
    template <typename Rng, typename Int>
    requires detail::concepts::droppable_last_range<Rng, Int>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, const Int n) const -> Rng {
      GENEX_ASSERT(n >= 0);
      actions::erase(
        rng, genex::detail::before_end(rng, n), iterators::end(rng));
      return std::forward<Rng>(rng);
    }

    template <typename Int>
    requires std::integral<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int n) const noexcept(
      SAFE_CTOR(drop_last_fn) and SAFE_MOVE(Int)) {
      GENEX_ASSERT(n >= 0);
      return meta::bind_back(drop_last_fn{}, n);
    }
  };

  export inline constexpr drop_last_fn drop_last{};
}
