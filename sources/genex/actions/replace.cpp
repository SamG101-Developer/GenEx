module;
#include <genex/detail/macros.hpp>

export module genex.actions.replace;
export import genex.pipe;
import genex.concepts;
import genex.detail.partition_impl;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename Old, typename New, typename Proj>
  concept replaceable_range =
    forward_range<Rng> and
    permutable<iterator_t<Rng>> and
    indirect_equivalence_relation<
      operations::eq,
      projected<iterator_t<Rng>, Proj>,
      std::remove_cvref_t<Old> const*> and
    std::convertible_to<New, range_value_t<Rng>>;
}

namespace genex::actions {
  struct replace_fn : pipe_closure {
    template <
      typename Rng, typename Old, typename New, typename Proj = meta::identity>
    requires detail::concepts::replaceable_range<Rng, Old, New, Proj>
    constexpr auto operator()(
      Rng &&rng, Old old_val, New new_val, Proj proj = {}) const -> Rng {
      auto [first, last] = iterators::iter_pair(rng);
      if constexpr (algorithms::detail::cheap_elements<iterator_t<Rng>>) {
        const auto replacement = static_cast<range_value_t<Rng>>(new_val);
        for (; first != last; ++first) {
          const bool matches = operations::eq{}(meta::invoke(proj, *first), old_val);
          *first = matches ? replacement : *first;
        }
      }
      else {
        for (; first != last; ++first) {
          if (operations::eq{}(meta::invoke(proj, *first), old_val)) { *first = new_val; }
        }
      }
      return std::forward<Rng>(rng);
    }

    template <typename Old, typename New, typename Proj = meta::identity>
    requires closure_value<Old>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Old &&old_val, New new_val, Proj proj = {}) const noexcept(
      SAFE_CTOR(replace_fn) and SAFE_CTOR(std::decay_t<Old>, Old) and
      SAFE_MOVE(New) and SAFE_MOVE(Proj)) {
      return meta::bind_back(
        replace_fn{}, std::forward<Old>(old_val), std::move(new_val),
        std::move(proj));
    }
  };

  export inline constexpr replace_fn replace{};
}
