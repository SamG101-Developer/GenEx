module;
#include <genex/detail/macros.hpp>

export module genex.actions.take_while;
export import genex.pipe;
import genex.actions.erase;
import genex.algorithms.find_if_not;
import genex.concepts;
import genex.iterators.access;
import genex.meta;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename Pred>
  concept takeable_while_range =
    forward_range<Rng> and
    has_member_erase<Rng> and
    indirect_unary_predicate<Pred, iterator_t<Rng>>;
}

namespace genex::actions {
  struct take_while_fn : pipe_closure {
    template <typename Rng, typename Pred>
    requires detail::concepts::takeable_while_range<Rng, Pred>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Pred pred) const -> Rng {
      actions::erase(
        rng,
        genex::find_if_not(iterators::begin(rng), iterators::end(rng), pred),
        iterators::end(rng));
      return std::forward<Rng>(rng);
    }

    template <typename Pred>
    requires closure_callable<Pred>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Pred pred) const noexcept(
      SAFE_CTOR(take_while_fn) and SAFE_MOVE(Pred)) {
      return meta::bind_back(take_while_fn{}, std::forward<Pred>(pred));
    }
  };

  export inline constexpr take_while_fn take_while{};
}
