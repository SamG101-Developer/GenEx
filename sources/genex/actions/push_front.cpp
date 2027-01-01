module;
#include <genex/detail/macros.hpp>

export module genex.actions.push_front;
export import genex.pipe;
import genex.actions.insert;
import genex.concepts;
import genex.iterators.access;
import genex.meta;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename E>
  concept front_insertable_range =
    input_range<Rng> and
    std::constructible_from<range_value_t<Rng>, E&&>;

  template <typename Rng, typename E>
  concept front_insertable_select_emplace_front =
    front_insertable_range<Rng, E> and
    has_member_emplace_front<Rng>;

  template <typename Rng, typename E>
  concept front_insertable_select_push_front =
    front_insertable_range<Rng, E> and
    has_member_push_front<Rng> and
    not has_member_emplace_front<Rng>;

  template <typename Rng, typename E>
  concept front_insertable_select_insert =
    front_insertable_range<Rng, E> and
    has_member_insert<Rng> and
    not has_member_push_front<Rng> and
    not has_member_emplace_front<Rng>;
}

namespace genex::actions {
  struct push_front_fn : pipe_closure {
    template <typename Rng, typename E>
    requires detail::concepts::front_insertable_select_emplace_front<Rng, E>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, E elem) const -> Rng {
      rng.emplace_front(std::move(elem));
      return std::forward<Rng>(rng);
    }

    template <typename Rng, typename E>
    requires detail::concepts::front_insertable_select_push_front<Rng, E>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, E elem) const -> Rng {
      rng.push_front(std::move(elem));
      return std::forward<Rng>(rng);
    }

    template <typename Rng, typename E>
    requires detail::concepts::front_insertable_select_insert<Rng, E>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, E elem) const -> Rng {
      actions::insert(rng, iterators::begin(rng), std::move(elem));
      return std::forward<Rng>(rng);
    }

    template <typename E>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      E elem) const noexcept(
      SAFE_CTOR(push_front_fn) and SAFE_MOVE(E)) {
      return meta::bind_back(push_front_fn{}, std::move(elem));
    }
  };

  export inline constexpr push_front_fn push_front{};
}
