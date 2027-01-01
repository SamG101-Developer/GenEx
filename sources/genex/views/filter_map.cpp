module;
#include <genex/detail/macros.hpp>

export module genex.views.filter_map;
export import genex.pipe;
import genex.concepts;
import genex.detail.iterator_ops;
import genex.iterators.iter_pair;
import genex.meta;
import std;

namespace genex::views::detail::concepts {
  /// Something that might hold a value: a @c std::optional, or a pointer.
  template <typename T>
  concept optional_like =
    std::is_object_v<T> and
    std::move_constructible<T> and
    requires(const T &t) {
      static_cast<bool>(t);
      { *t } -> std::common_reference_with<decltype(*t)>;
    };

  template <typename I, typename F, typename Proj>
  using filter_mapped_t = std::invoke_result_t<
    F&, std::invoke_result_t<Proj&, iter_reference_t<I>>>;

  template <typename I, typename S, typename F, typename Proj>
  concept filter_mappable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    indirectly_unary_invocable<Proj, I> and
    indirectly_unary_invocable<F, projected<I, Proj>> and
    std::move_constructible<F> and
    std::move_constructible<Proj> and
    optional_like<std::remove_cvref_t<filter_mapped_t<I, F, Proj>>> and
    std::constructible_from<
      std::remove_cvref_t<filter_mapped_t<I, F, Proj>>, filter_mapped_t<I, F, Proj>>;

  template <typename Rng, typename F, typename Proj>
  concept filter_mappable_range =
    non_dangling_range<Rng> and
    input_range<Rng> and
    filter_mappable_iters<iterator_t<Rng>, sentinel_t<Rng>, F, Proj>;

  template <typename I, typename S, typename F, typename Proj, typename Out>
  concept filter_map_appendable_iters =
    filter_mappable_iters<I, S, F, Proj> and
    has_member_push_back<Out> and
    requires(Out &out, filter_mapped_t<I, F, Proj> &&mapped) {
      out.push_back(*std::forward<filter_mapped_t<I, F, Proj>>(mapped));
    };
}

namespace genex::views::detail::impl {
  struct filter_map_sentinel {};

  /// Holds what "F" returned for the current element, so that it's only called
  /// once for each one, rather than again on every dereference.
  template <typename I, typename S, typename F, typename Proj>
  requires concepts::filter_mappable_iters<I, S, F, Proj>
  struct filter_map_iterator :
    genex::detail::iterator_ops<filter_map_iterator<I, S, F, Proj>> {
    using mapped_type = std::remove_cvref_t<concepts::filter_mapped_t<I, F, Proj>>;

    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS meta::box<F> f;
    GENEX_NO_UNIQUE_ADDRESS meta::box<Proj> proj;
    // Boxed because assigning to an optional that holds references, such as a
    // tuple of them, would write through them instead of replacing them.
    meta::box<mapped_type> cur{};

    using reference = decltype(*std::declval<const mapped_type&>());
    using value_type = std::remove_cvref_t<reference>;
    using pointer = void;
    using difference_type = iter_difference_t<I>;
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = iterator_category;

    GENEX_INLINE constexpr filter_map_iterator() = default;

    GENEX_INLINE constexpr filter_map_iterator(
      I first, S last, F f, Proj proj) :
      it(std::move(first)), st(std::move(last)),
      f(std::move(f)), proj(std::move(proj)) {
      fwd_to_valid();
    }

    GENEX_INLINE constexpr auto deref() const -> reference {
      return **cur;
    }

    GENEX_INLINE constexpr auto next() -> void {
      ++it;
      fwd_to_valid();
    }

    GENEX_INLINE friend constexpr auto operator==(
      const filter_map_iterator &self, const filter_map_iterator &that) -> bool
    requires std::equality_comparable<I> {
      return self.it == that.it;
    }

    GENEX_INLINE friend constexpr auto operator==(
      const filter_map_iterator &self, filter_map_sentinel) -> bool {
      return self.it == self.st;
    }

  private:
    constexpr auto fwd_to_valid() -> void {
      for (; it != st; ++it) {
        cur = meta::box<mapped_type>(
          mapped_type(meta::invoke(*f, meta::invoke(*proj, *it))));
        if (static_cast<bool>(*cur)) { return; }
      }
    }
  };

  template <typename I, typename S, typename F, typename Proj>
  requires concepts::filter_mappable_iters<I, S, F, Proj>
  struct filter_map_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS F f;
    GENEX_NO_UNIQUE_ADDRESS Proj proj;

    GENEX_INLINE constexpr filter_map_view(
      I first, S last, F f, Proj proj) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) :
      it(std::move(first)), st(std::move(last)),
      f(std::move(f)), proj(std::move(proj)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return filter_map_iterator<I, S, F, Proj>(it, st, f, proj);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return filter_map_sentinel();
    }

    /// Nothing has to be held between elements here, so a value "F" returned in
    /// an optional can be moved out of it. Iterating can only copy them.
    template <typename Out>
    requires concepts::filter_map_appendable_iters<I, S, F, Proj, Out>
    constexpr auto append_to(Out &out) const -> void {
      using mapped_t = concepts::filter_mapped_t<I, F, Proj>;
      auto func = f;
      auto project = proj;
      for (auto cur = it; cur != st; ++cur) {
        auto &&mapped = meta::invoke(func, meta::invoke(project, *cur));
        if (static_cast<bool>(mapped)) { out.push_back(*std::forward<mapped_t>(mapped)); }
      }
    }
  };
}

namespace genex::views {
  /// Calls "f" on each element, and keeps the values of the optionals it returns
  /// that have one. It's a "transform" and a "filter" in one step.
  struct filter_map_fn : pipe_closure {
    template <
      typename I, typename S, typename F, typename Proj = meta::identity>
    requires detail::concepts::filter_mappable_iters<I, S, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, F f, Proj proj = {}) const noexcept(
      SAFE_IMPL_CTOR(filter_map_view, I, S, F, Proj) and SAFE_MOVE(I) and
      SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return detail::impl::filter_map_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename Rng, typename F, typename Proj = meta::identity>
    requires detail::concepts::filter_mappable_range<Rng, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, F f, Proj proj = {}) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(filter_map_view, iterator_t<Rng>, sentinel_t<Rng>, F, Proj) and
      SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::filter_map_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename F, typename Proj = meta::identity>
    requires closure_callable<F>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      F f, Proj proj = {}) const noexcept(
      SAFE_CTOR(filter_map_fn) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return meta::bind_back(filter_map_fn{}, std::move(f), std::move(proj));
    }
  };

  export inline constexpr filter_map_fn filter_map{};
}
