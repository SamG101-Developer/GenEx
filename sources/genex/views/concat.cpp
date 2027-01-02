module;
#include <genex/detail/macros.hpp>

export module genex.views.concat;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.access;
import genex.iterators.distance;
import genex.subrange;
import std;

namespace genex::views::detail::concepts {
  template <typename T1, typename T2>
  struct concatable_iters_helper : std::false_type {
  };

  template <typename... Is, typename... Ss>
  requires (sizeof...(Is) > 0 and sizeof...(Is) == sizeof...(Ss))
  struct concatable_iters_helper<std::tuple<Is...>, std::tuple<Ss...>> {
    static constexpr bool value =
      (std::input_iterator<Is> and ...) and
      (std::sentinel_for<Ss, Is> and ...);
  };

  template <typename T1, typename T2>
  concept concatable_iters =
    concatable_iters_helper<T1, T2>::value;

  template <typename... Rngs>
  concept concatable_range =
    (non_dangling_range<Rngs> and ...) and
    (input_range<Rngs> and ...) and
    concatable_iters<
      std::tuple<iterator_t<Rngs>...>, std::tuple<sentinel_t<Rngs>...>>;

  /// Whether any position can be worked out from its index alone.
  template <typename... Rngs>
  concept randomly_concatable_range =
    concatable_range<Rngs...> and
    (std::random_access_iterator<iterator_t<Rngs>> and ...) and
    (std::sized_sentinel_for<sentinel_t<Rngs>, iterator_t<Rngs>> and ...);

  template <typename... Rngs>
  concept bidirectionally_concatable_range =
    concatable_range<Rngs...> and
    (std::bidirectional_iterator<iterator_t<Rngs>> and ...);

  /// Whether there's an end to go backwards from, when it isn't an index.
  template <typename... Rngs>
  concept reachably_concatable_range =
    bidirectionally_concatable_range<Rngs...> and
    (not randomly_concatable_range<Rngs...>) and
    (std::convertible_to<sentinel_t<Rngs>, iterator_t<Rngs>> and ...);

  /// "Out" goes first here, as the ranges are a pack.
  template <typename Out, typename... Rngs>
  concept concat_appendable_range =
    (sized_range<Rngs> and ...) and
    (std::same_as<iterator_t<Rngs>, sentinel_t<Rngs>> and ...) and
    (std::derived_from<iter_category_t<iterator_t<Rngs>>, std::forward_iterator_tag> and ...) and
    (requires(Out &out, iterator_t<Rngs> i) { out.insert(out.end(), i, i); } and ...);
}

namespace genex::views::detail::impl {
  struct concat_sentinel {};

  /// The ranges before the active one are all at their ends, and those after it
  /// are all at their starts.
  template <typename... Rngs>
  requires concepts::concatable_range<Rngs...>
  struct concat_iterator :
    genex::detail::iterator_ops<concat_iterator<Rngs...>> {
    // Only going backwards needs to know where each range starts.
    using firsts_t = std::conditional_t<
      concepts::bidirectionally_concatable_range<Rngs...>,
      std::tuple<iterator_t<Rngs>...>, std::monostate>;

    std::tuple<iterator_t<Rngs>...> its;
    std::tuple<sentinel_t<Rngs>...> sts;
    GENEX_NO_UNIQUE_ADDRESS firsts_t firsts;
    std::size_t active = 0;

    using value_type = std::common_type_t<
      iter_value_t<iterator_t<Rngs>>...>;
    using reference = std::common_reference_t<
      iter_reference_t<iterator_t<Rngs>>...>;
    using difference_type = std::common_type_t<
      iter_difference_t<iterator_t<Rngs>>...>;
    using iterator_concept = std::conditional_t<
      concepts::randomly_concatable_range<Rngs...>, std::random_access_iterator_tag, std::conditional_t<
      concepts::bidirectionally_concatable_range<Rngs...>, std::bidirectional_iterator_tag, std::conditional_t<
      (std::forward_iterator<iterator_t<Rngs>> and ...), std::forward_iterator_tag, std::input_iterator_tag>>>;
    using iterator_category = legacy_iter_category_t<
      reference, iterator_concept>;

    GENEX_INLINE constexpr concat_iterator() = default;

    GENEX_INLINE constexpr concat_iterator(
      std::tuple<iterator_t<Rngs>...> first,
      std::tuple<sentinel_t<Rngs>...> last) :
      its(std::move(first)), sts(std::move(last)) {
      if constexpr (concepts::bidirectionally_concatable_range<Rngs...>) { firsts = its; }
      settle<0>();
    }

    /// The end, where "ends" is "last" as iterators.
    GENEX_INLINE constexpr concat_iterator(
      std::tuple<iterator_t<Rngs>...> first,
      std::tuple<iterator_t<Rngs>...> ends,
      std::tuple<sentinel_t<Rngs>...> last)
    requires concepts::bidirectionally_concatable_range<Rngs...> :
      its(std::move(ends)), sts(std::move(last)),
      firsts(std::move(first)), active(sizeof...(Rngs)) {
    }

    GENEX_INLINE constexpr auto deref() const -> decltype(auto) {
      return deref_impl<0>();
    }

    GENEX_INLINE constexpr auto next() -> void {
      inc_impl<0>();
    }

    GENEX_INLINE constexpr auto prev() -> void
    requires concepts::bidirectionally_concatable_range<Rngs...> {
      dec_impl<sizeof...(Rngs)>();
    }

    GENEX_INLINE constexpr auto advance_by(
      const difference_type n) -> void
    requires concepts::randomly_concatable_range<Rngs...> {
      if (n < 0) { retreat_impl<sizeof...(Rngs)>(-n); }
      else { advance_impl<0>(n); }
    }

    /// Each range is somewhere between its start and its end, so what they've all
    /// moved by adds up to this, whichever of them are active.
    GENEX_INLINE constexpr auto distance_to(
      const concat_iterator &that) const -> difference_type
    requires concepts::randomly_concatable_range<Rngs...> {
      return [&]<std::size_t... Is>(std::index_sequence<Is...>) -> difference_type {
        return (static_cast<difference_type>(std::get<Is>(that.its) - std::get<Is>(its)) + ...);
      }(std::index_sequence_for<Rngs...>{});
    }

    GENEX_INLINE friend constexpr auto operator==(
      const concat_iterator &self, const concat_iterator &that) -> bool {
      return self.active == that.active and self.template equal_impl<0>(that);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const concat_iterator &self, const concat_sentinel &) -> bool {
      return self.active == sizeof...(Rngs);
    }

  private:
    template <std::size_t I>
    GENEX_INLINE constexpr auto deref_impl() const -> reference {
      if constexpr (I < sizeof...(Rngs)) {
        if (active == I) { return *std::get<I>(its); }
        return deref_impl<I + 1>();
      }
      else {
        std::unreachable();
      }
    }

    template <std::size_t I>
    GENEX_INLINE constexpr auto inc_impl() -> void {
      if constexpr (I < sizeof...(Rngs)) {
        if (active == I) {
          ++std::get<I>(its);
          settle<I>();
          return;
        }
        inc_impl<I + 1>();
      }
    }

    /// Steps back in the range before "I", or the closest one before that with
    /// any elements to step back over.
    template <std::size_t I>
    GENEX_INLINE constexpr auto dec_impl() -> void {
      if constexpr (I > 0) {
        if (active >= I - 1 and std::get<I - 1>(its) != std::get<I - 1>(firsts)) {
          --std::get<I - 1>(its);
          active = I - 1;
          return;
        }
        dec_impl<I - 1>();
      }
    }

    template <std::size_t I>
    GENEX_INLINE constexpr auto advance_impl(difference_type n) -> void {
      if constexpr (I < sizeof...(Rngs)) {
        if (active <= I) {
          auto &it = std::get<I>(its);
          const auto left = static_cast<difference_type>(std::get<I>(sts) - it);
          const auto step = std::min(n, left);
          it += static_cast<iter_difference_t<iterator_t<std::tuple_element_t<I, std::tuple<Rngs...>>>>>(step);
          active = I;
          if (n < left) { return; }
          active = I + 1;
          n -= step;
        }
        advance_impl<I + 1>(n);
      }
    }

    template <std::size_t I>
    GENEX_INLINE constexpr auto retreat_impl(difference_type n) -> void {
      if constexpr (I > 0) {
        if (active >= I - 1) {
          auto &it = std::get<I - 1>(its);
          const auto passed = static_cast<difference_type>(it - std::get<I - 1>(firsts));
          const auto step = std::min(n, passed);
          it -= static_cast<iter_difference_t<iterator_t<std::tuple_element_t<I - 1, std::tuple<Rngs...>>>>>(step);
          if (n <= passed) {
            active = I - 1;
            return;
          }
          n -= step;
        }
        retreat_impl<I - 1>(n);
      }
    }

    template <std::size_t I>
    GENEX_INLINE constexpr auto equal_impl(
      const concat_iterator &that) const -> bool {
      if constexpr (I < sizeof...(Rngs)) {
        if (active == I) { return std::get<I>(its) == std::get<I>(that.its); }
        return equal_impl<I + 1>(that);
      }
      else { return true; }
    }

    template <std::size_t I>
    GENEX_INLINE constexpr auto settle() -> void {
      if constexpr (I < sizeof...(Rngs)) {
        if (std::get<I>(its) == std::get<I>(sts)) {
          active = I + 1;
          settle<I + 1>();
        }
      }
    }
  };

  /// An end that turns into an iterator for anything that goes backwards from
  /// it. This is a "reachable_end" that only makes the iterator when it's asked
  /// for, as they're big here: the views on top of this keep a copy of the end,
  /// and with an iterator in it "transform" was much slower to collect on GCC.
  template <typename... Rngs>
  requires concepts::reachably_concatable_range<Rngs...>
  struct concat_end {
    std::tuple<iterator_t<Rngs>...> its;
    std::tuple<sentinel_t<Rngs>...> sts;

    [[nodiscard]] GENEX_INLINE constexpr operator concat_iterator<Rngs...>() const {
      return concat_iterator<Rngs...>(its, std::tuple<iterator_t<Rngs>...>(sts), sts);
    }

    GENEX_INLINE friend constexpr auto operator==(
      const concat_iterator<Rngs...> &self, const concat_end &) -> bool {
      return self == concat_sentinel{};
    }
  };

  template <typename... Rngs>
  requires concepts::concatable_range<Rngs...>
  struct concat_view : view_base {
    std::tuple<iterator_t<Rngs>...> its;
    std::tuple<sentinel_t<Rngs>...> sts;

    GENEX_INLINE constexpr concat_view(
      std::tuple<iterator_t<Rngs>...> first, std::tuple<sentinel_t<Rngs>...> last) noexcept(
      SAFE_MOVE(std::tuple<iterator_t<Rngs>...>) and SAFE_MOVE(std::tuple<sentinel_t<Rngs>...>)) :
      its(std::move(first)), sts(std::move(last)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return concat_iterator<Rngs...>(its, sts);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return concat_sentinel{};
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
    requires concepts::reachably_concatable_range<Rngs...> {
      return concat_end<Rngs...>{its, sts};
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const
    requires concepts::randomly_concatable_range<Rngs...> {
      return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return concat_iterator<Rngs...>(
          its, std::make_tuple((std::get<Is>(its) + (std::get<Is>(sts) - std::get<Is>(its)))...), sts);
      }(std::index_sequence_for<Rngs...>{});
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const -> std::size_t
    requires (sized_range<Rngs> and ...) {
      return size_impl<0>();
    }

    /// Each range can be inserted in one go, which a single loop stepping
    /// between them would have to do one by one.
    template <typename Out>
    requires concepts::concat_appendable_range<Out, Rngs...>
    constexpr auto append_to(Out &out) const -> void {
      if constexpr (has_member_reserve<Out>) { out.reserve(size()); }
      [&]<std::size_t... Is>(std::index_sequence<Is...>) -> void {
        (out.insert(out.end(), std::get<Is>(its), std::get<Is>(sts)), ...);
      }(std::index_sequence_for<Rngs...>{});
    }

  private:
    template <std::size_t I>
    requires (sized_range<Rngs> and ...)
    GENEX_INLINE constexpr auto size_impl() const -> std::size_t {
      if constexpr (I >= sizeof...(Rngs)) { return 0; }
      else {
        auto const &it = std::get<I>(its);
        auto const &st = std::get<I>(sts);
        return static_cast<std::size_t>(
          iterators::distance(it, st)) + size_impl<I + 1>();
      }
    }
  };
}

namespace genex::views {
  struct concat_fn : pipe_closure {
    template <typename... Is, typename... Ss>
    requires detail::concepts::concatable_iters<std::tuple<Is...>, std::tuple<Ss...>>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      std::tuple<Is...> first, std::tuple<Ss...> last) const noexcept(
      SAFE_CTOR(detail::impl::concat_view<genex::subrange<Is, Ss>...>, std::tuple<Is...>, std::tuple<Ss...>) and
      SAFE_MOVE(std::tuple<Is...>) and SAFE_MOVE(std::tuple<Ss...>)) {
      return detail::impl::concat_view<genex::subrange<Is, Ss>...>(
        std::move(first), std::move(last));
    }

    template <typename... Rngs>
    requires (detail::concepts::concatable_range<Rngs...> and sizeof...(Rngs) > 1)
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rngs &&... ranges) const noexcept(
      (SAFE_CALL(decltype(iterators::begin), Rngs&) and ...) and
      (SAFE_CALL(decltype(iterators::end), Rngs&) and ...) and
      SAFE_CTOR(
        detail::impl::concat_view<Rngs...>,
        std::tuple<iterator_t<Rngs>...>, std::tuple<sentinel_t<Rngs>...>) and
      SAFE_MOVE(std::tuple<iterator_t<Rngs>...>) and
      SAFE_MOVE(std::tuple<sentinel_t<Rngs>...>)) {
      return detail::impl::concat_view<Rngs...>(
        std::make_tuple(iterators::begin(ranges)...),
        std::make_tuple(iterators::end(ranges)...));
    }
  };

  export inline constexpr concat_fn concat{};
}
