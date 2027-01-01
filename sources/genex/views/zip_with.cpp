module;
#include <genex/detail/macros.hpp>

export module genex.views.zip_with;
export import genex.pipe;
import genex.concepts;
import genex.detail.range_closure;
import genex.views.transform;
import genex.views.zip;
import std;

namespace genex::views::detail::concepts {
  template <typename I1, typename S1, typename I2, typename S2, typename F>
  concept zip_withable_iters =
    std::input_iterator<I1> and
    std::input_iterator<I2> and
    std::sentinel_for<S1, I1> and
    std::sentinel_for<S2, I2> and
    std::invocable<F&, iter_reference_t<I1>, iter_reference_t<I2>> and
    std::copy_constructible<F>;

  template <typename Rng1, typename Rng2, typename F>
  concept zip_withable_range =
    non_dangling_range<Rng1> and
    non_dangling_range<Rng2> and
    input_range<Rng1> and
    input_range<Rng2> and
    zip_withable_iters<
      iterator_t<Rng1>, sentinel_t<Rng1>, iterator_t<Rng2>, sentinel_t<Rng2>, F>;
}

namespace genex::views::detail::impl {
  template <typename F>
  struct zip_applier {
    GENEX_NO_UNIQUE_ADDRESS F f;

    template <typename Tup>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Tup &&tup) const -> decltype(auto) {
      return std::apply(f, std::forward<Tup>(tup));
    }
  };
}

namespace genex::views {
  struct zip_with_fn : pipe_closure {
    template <typename Rng1, typename Rng2, typename F>
    requires detail::concepts::zip_withable_range<Rng1, Rng2, F>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2, F f) const {
      return transform(
        zip(rng1, rng2),
        detail::impl::zip_applier<F>{std::move(f)});
    }

    template <typename Rng2, typename F>
    requires (input_range<Rng2> and not range<F>)
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng2 &&rng2, F f) const {
      return genex::detail::bind_range_back(
        zip_with_fn{}, std::forward<Rng2>(rng2), std::move(f));
    }
  };

  export inline constexpr zip_with_fn zip_with{};
}
