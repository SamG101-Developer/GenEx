module;
#include <genex/detail/macros.hpp>

export module genex.actions.slice;
export import genex.pipe;
import genex.actions.erase;
import genex.concepts;
import genex.iterators.access;
import genex.iterators.next;
import genex.meta;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename Int>
  concept sliceable_range =
    forward_range<Rng> and
    has_member_erase<Rng> and
    std::integral<Int>;
}

namespace genex::actions {
  struct slice_fn : pipe_closure {
    template <typename Rng, typename Int>
    requires detail::concepts::sliceable_range<Rng, Int>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Int from, Int to) const -> Rng {
      // The tail goes first, so that erasing the front only moves what's kept.
      actions::erase(
        rng, iterators::next(
          iterators::next(iterators::begin(rng), from, iterators::end(rng)),
          to - from, iterators::end(rng)),
        iterators::end(rng));
      actions::erase(
        rng, iterators::begin(rng),
        iterators::next(iterators::begin(rng), from, iterators::end(rng)));
      return std::forward<Rng>(rng);
    }

    template <typename Rng, typename Int>
    requires detail::concepts::sliceable_range<Rng, Int>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Int from) const -> Rng {
      actions::erase(
        rng, iterators::begin(rng),
        iterators::next(iterators::begin(rng), from, iterators::end(rng)));
      return std::forward<Rng>(rng);
    }

    template <typename Int>
    requires std::integral<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int from, const Int to) const noexcept(
      SAFE_CTOR(slice_fn) and SAFE_MOVE(Int)) {
      return meta::bind_back(slice_fn{}, from, to);
    }

    template <typename Int>
    requires std::integral<Int>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const Int from) const noexcept(
      SAFE_CTOR(slice_fn) and SAFE_MOVE(Int)) {
      return meta::bind_back(slice_fn{}, from);
    }
  };

  export inline constexpr slice_fn slice{};
}
