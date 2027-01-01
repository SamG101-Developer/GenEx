module;
#include <genex/detail/macros.hpp>

export module genex.views.transform;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.detail.reachable_end;
import genex.iterators.distance;
import genex.iterators.iter_pair;
import genex.meta;
import std;

namespace genex::views::detail::concepts {
  template <typename I, typename S, typename F, typename Proj>
  concept transformable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    indirectly_unary_invocable<Proj, I> and
    indirectly_unary_invocable<F, projected<I, Proj>> and
    std::move_constructible<F> and
    std::move_constructible<Proj>;

  template <typename Rng, typename F, typename Proj>
  concept transformable_range =
    non_dangling_range<Rng> and
    input_range<Rng> and
    transformable_iters<iterator_t<Rng>, sentinel_t<Rng>, F, Proj>;
}

namespace genex::views::detail::impl {
  template <typename S>
  struct transform_sentinel {
    GENEX_NO_UNIQUE_ADDRESS S st;
  };

  template <typename I, typename S, typename F, typename Proj>
  requires concepts::transformable_iters<I, S, F, Proj>
  struct transform_iterator :
    genex::detail::adaptor_ops<transform_iterator<I, S, F, Proj>> {
    I it;
    GENEX_NO_UNIQUE_ADDRESS meta::box<F> f;
    GENEX_NO_UNIQUE_ADDRESS meta::box<Proj> proj;

    using projected_reference_type = std::invoke_result_t<
      Proj&, iter_reference_t<I>>;
    using transformed_reference_type = std::invoke_result_t<
      F&, projected_reference_type>;

    using value_type = std::remove_cvref_t<transformed_reference_type>;
    using reference = transformed_reference_type;
    using pointer = void;
    using difference_type = iter_difference_t<I>;
    using iterator_concept = iter_strength_t<I>;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr transform_iterator() = default;
    GENEX_INLINE constexpr transform_iterator(I it, F f, Proj proj = {}) :
      it(std::move(it)), f(std::move(f)), proj(std::move(proj)) {
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return meta::invoke(*f, meta::invoke(*proj, *it));
    }

    template <typename S2>
    GENEX_INLINE friend constexpr auto operator==(
      const transform_iterator &self,
      const transform_sentinel<S2> &that)-> bool {
      return recursive_eq(self.it, that.st);
    }

  private:
    template <typename I2, typename S2>
    GENEX_INLINE static constexpr auto recursive_eq(I2 i, S2 s) -> bool {
      if constexpr (requires { i == s; }) { return i == s; }
      else { return recursive_eq(i.it, s); }
    }
  };

  template <typename I, typename S, typename F, typename Proj>
  requires concepts::transformable_iters<I, S, F, Proj>
  struct transform_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS F f;
    GENEX_NO_UNIQUE_ADDRESS Proj proj;

    GENEX_INLINE constexpr transform_view(
      I first, S last, F f, Proj proj) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) :
      it(std::move(first)), st(std::move(last)),
      f(std::move(f)), proj(std::move(proj)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return transform_iterator<I, S, F, Proj>{it, f, proj};
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
      requires std::convertible_to<S, I>
      and std::semiregular<transform_iterator<I, S, F, Proj>> {
      return genex::detail::make_end<I, S>(
        transform_iterator<I, S, F, Proj>{st, f, proj}, transform_sentinel(st));
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return transform_sentinel(st);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const
      requires requires { iterators::distance(it, st); } {
      return iterators::distance(it, st);
    }
  };
}

namespace genex::views {
  struct transform_fn : pipe_closure {
    template <
      typename I, typename S, typename F, typename Proj = meta::identity>
    requires detail::concepts::transformable_iters<I, S, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, F f, Proj proj = {}) const noexcept(
      SAFE_IMPL_CTOR(transform_view, I, S, F, Proj) and SAFE_MOVE(I) and
      SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return detail::impl::transform_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename Rng, typename F, typename Proj = meta::identity>
    requires detail::concepts::transformable_range<Rng, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, F f, Proj proj = {}) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(transform_view, iterator_t<Rng>, sentinel_t<Rng>, F, Proj) and
      SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::transform_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename F, typename Proj = meta::identity>
    requires closure_callable<F>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      F f, Proj proj = {}) const noexcept(
      SAFE_CTOR(transform_fn) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return meta::bind_back(transform_fn{}, std::move(f), std::move(proj));
    }
  };

  export inline constexpr transform_fn transform{};
}
