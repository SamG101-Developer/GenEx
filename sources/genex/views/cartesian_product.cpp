module;
#include <genex/detail/macros.hpp>

export module genex.views.cartesian_product;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.detail.range_closure;
import genex.detail.tuple;
import genex.iterators.access;
import genex.subrange;
import std;

namespace genex::views::detail::concepts {
  template <typename T1, typename T2>
  struct cartesian_productable_iters_helper : std::false_type {
  };

  /// Every range but the first is walked once for each element of the ones
  /// before it, so they have to allow more than one pass.
  template <typename I, typename... Is, typename S, typename... Ss>
  requires (sizeof...(Is) == sizeof...(Ss))
  struct cartesian_productable_iters_helper<std::tuple<I, Is...>, std::tuple<S, Ss...>> {
    static constexpr bool value =
      std::input_iterator<I> and
      std::sentinel_for<S, I> and
      (std::forward_iterator<Is> and ...) and
      (std::sentinel_for<Ss, Is> and ...);
  };

  template <typename T1, typename T2>
  concept cartesian_productable_iters =
    cartesian_productable_iters_helper<T1, T2>::value;

  template <typename... Rngs>
  concept cartesian_productable_range =
    (non_dangling_range<Rngs> and ...) and
    (input_range<Rngs> and ...) and
    cartesian_productable_iters<
      std::tuple<iterator_t<Rngs>...>, std::tuple<sentinel_t<Rngs>...>>;
}

namespace genex::views::detail::impl {
  struct cartesian_product_sentinel {};

  template <typename... Rngs>
  requires concepts::cartesian_productable_range<Rngs...>
  struct cartesian_product_iterator :
    genex::detail::iterator_ops<cartesian_product_iterator<Rngs...>> {
    std::tuple<iterator_t<Rngs>...> firsts;
    std::tuple<iterator_t<Rngs>...> its;
    std::tuple<sentinel_t<Rngs>...> sts;
    bool done = true;

    using value_type = std::tuple<iter_value_t<iterator_t<Rngs>>...>;
    using reference = std::tuple<iter_reference_t<iterator_t<Rngs>>...>;
    using difference_type = std::common_type_t<iter_difference_t<iterator_t<Rngs>>...>;
    using iterator_concept = std::conditional_t<
      (std::forward_iterator<iterator_t<Rngs>> and ...),
      std::forward_iterator_tag, std::input_iterator_tag>;
    using iterator_category = legacy_iter_category_t<reference, iterator_concept>;

    GENEX_INLINE constexpr cartesian_product_iterator() = default;

    /// If any range is empty then so is the product, even though the first range
    /// might still have elements.
    GENEX_INLINE constexpr cartesian_product_iterator(
      std::tuple<iterator_t<Rngs>...> first,
      std::tuple<sentinel_t<Rngs>...> last) :
      firsts(std::move(first)), its(firsts), sts(std::move(last)),
      done(genex::detail::any_iterator_finished(its, sts)) {
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return genex::detail::deref_tuple(its);
    }

    GENEX_INLINE constexpr auto next() -> void {
      step<sizeof...(Rngs) - 1>();
    }

    GENEX_INLINE friend constexpr auto operator==(
      const cartesian_product_iterator &self,
      const cartesian_product_iterator &that) -> bool
    requires (std::equality_comparable<iterator_t<Rngs>> and ...) {
      return self.its == that.its;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const cartesian_product_iterator &self,
      cartesian_product_sentinel) -> bool {
      return self.done;
    }

  private:
    /// Counts like an odometer: the last range moves every time, and one that
    /// runs out starts again and moves the range before it.
    template <std::size_t N>
    GENEX_INLINE constexpr auto step() -> void {
      auto &it = std::get<N>(its);
      ++it;
      if (it != std::get<N>(sts)) { return; }
      if constexpr (N == 0) { done = true; }
      else {
        it = std::get<N>(firsts);
        step<N - 1>();
      }
    }
  };

  template <typename... Rngs>
  requires concepts::cartesian_productable_range<Rngs...>
  struct cartesian_product_view : view_base {
    std::tuple<iterator_t<Rngs>...> its;
    std::tuple<sentinel_t<Rngs>...> sts;

    GENEX_INLINE constexpr cartesian_product_view(
      std::tuple<iterator_t<Rngs>...> its,
      std::tuple<sentinel_t<Rngs>...> sts) noexcept(
      SAFE_MOVE(std::tuple<iterator_t<Rngs>...>) and
      SAFE_MOVE(std::tuple<sentinel_t<Rngs>...>)) :
      its(std::move(its)), sts(std::move(sts)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return cartesian_product_iterator<Rngs...>(its, sts);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return cartesian_product_sentinel();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const -> std::size_t
    requires (std::sized_sentinel_for<sentinel_t<Rngs>, iterator_t<Rngs>> and ...) {
      return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return (static_cast<std::size_t>(std::get<Is>(sts) - std::get<Is>(its)) * ...);
      }(std::index_sequence_for<Rngs...>{});
    }
  };
}

namespace genex::views {
  /// Every combination of one element from each range, as a tuple. The last
  /// range changes fastest, like the innermost of a set of nested loops.
  struct cartesian_product_fn : pipe_closure {
    template <typename... Is, typename... Ss>
    requires detail::concepts::cartesian_productable_iters<std::tuple<Is...>, std::tuple<Ss...>>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      std::tuple<Is...> first, std::tuple<Ss...> last) const noexcept(
      SAFE_CTOR(
        detail::impl::cartesian_product_view<genex::subrange<Is, Ss>...>, std::tuple<Is...>, std::tuple<Ss...>) and
      SAFE_MOVE(std::tuple<Is...>) and SAFE_MOVE(std::tuple<Ss...>)) {
      return detail::impl::cartesian_product_view<genex::subrange<Is, Ss>...>(
        std::move(first), std::move(last));
    }

    template <typename... Rngs>
    requires (detail::concepts::cartesian_productable_range<Rngs...> and sizeof...(Rngs) > 1)
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rngs &&... ranges) const noexcept(
      (SAFE_CALL(decltype(iterators::begin), Rngs&) and ...) and
      (SAFE_CALL(decltype(iterators::end), Rngs&) and ...) and
      SAFE_CTOR(
        detail::impl::cartesian_product_view<Rngs...>,
        std::tuple<iterator_t<Rngs>...>, std::tuple<sentinel_t<Rngs>...>) and
      SAFE_MOVE(std::tuple<iterator_t<Rngs>...>) and
      SAFE_MOVE(std::tuple<sentinel_t<Rngs>...>)) {
      return detail::impl::cartesian_product_view<Rngs...>(
        std::make_tuple(iterators::begin(ranges)...),
        std::make_tuple(iterators::end(ranges)...));
    }

    template <typename Rng2>
    requires forward_range<Rng2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng2 &&rng2) const {
      return genex::detail::bind_range_back(cartesian_product_fn{}, std::forward<Rng2>(rng2));
    }
  };

  export inline constexpr cartesian_product_fn cartesian_product{};
}
