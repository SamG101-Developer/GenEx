module;
#include <genex/detail/macros.hpp>

export module genex.views.flat_map;
export import genex.pipe;
import genex.concepts;
import genex.iterators.access;
import genex.iterators.iter_pair;
import genex.meta;
import genex.views.join;
import genex.views.transform;
import std;

namespace genex::views::detail::concepts {
  /// The inner range that "F" gives for an element, without any reference, but
  /// still "const" if that's how it's returned.
  template <typename I, typename F, typename Proj>
  using flat_mapped_t = std::remove_reference_t<
    std::invoke_result_t<F&, std::invoke_result_t<Proj&, iter_reference_t<I>>>>;

  template <typename I, typename S, typename F, typename Proj>
  concept flat_mappable_iters =
    std::input_iterator<I> and
    std::sentinel_for<S, I> and
    indirectly_unary_invocable<Proj, I> and
    indirectly_unary_invocable<F, projected<I, Proj>> and
    std::move_constructible<F> and
    std::move_constructible<Proj> and
    input_range<flat_mapped_t<I, F, Proj>>;

  template <typename Rng, typename F, typename Proj>
  concept flat_mappable_range =
    non_dangling_range<Rng> and
    input_range<Rng> and
    flat_mappable_iters<iterator_t<Rng>, sentinel_t<Rng>, F, Proj>;

  template <typename I, typename S, typename F, typename Proj, typename Out>
  concept flat_map_appendable_iters =
    flat_mappable_iters<I, S, F, Proj> and
    has_member_push_back<Out> and
    requires(Out &out, iterator_t<flat_mapped_t<I, F, Proj>> &it) { out.push_back(*it); };

  /// Whether an inner range can be copied into "Out" as a block of memory.
  template <typename Inner, typename Out>
  concept flat_map_insertable_range =
    std::contiguous_iterator<iterator_t<Inner>> and
    std::sized_sentinel_for<sentinel_t<Inner>, iterator_t<Inner>> and
    std::is_trivially_copyable_v<range_value_t<Inner>> and
    std::same_as<typename Out::value_type, range_value_t<Inner>> and
    requires(Out &out, const range_value_t<Inner> *p) { out.insert(out.end(), p, p); };
}

namespace genex::views::detail::impl {
  /// Iterates as a "transform" followed by a "join". Unlike a "join", it has no
  /// "size()", as working that out would call "F" on every element, and then
  /// collecting them would call it all over again.
  template <typename I, typename S, typename F, typename Proj>
  requires concepts::flat_mappable_iters<I, S, F, Proj>
  struct flat_map_view : view_base {
    I it;
    GENEX_NO_UNIQUE_ADDRESS S st;
    GENEX_NO_UNIQUE_ADDRESS F f;
    GENEX_NO_UNIQUE_ADDRESS Proj proj;

    GENEX_INLINE constexpr flat_map_view(
      I first, S last, F f, Proj proj) noexcept(
      SAFE_MOVE(I) and SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) :
      it(std::move(first)), st(std::move(last)),
      f(std::move(f)), proj(std::move(proj)) {
    }

    [[nodiscard]] GENEX_INLINE constexpr auto begin() const {
      return views::join(views::transform(it, st, f, proj)).begin();
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const {
      return views::join(views::transform(it, st, f, proj)).end();
    }

    /// Each inner range only has to last as long as it takes to copy, so unlike
    /// when iterating, one returned by value doesn't need storing anywhere. As
    /// with "join", only long ones are worth inserting whole.
    template <typename Out>
    requires concepts::flat_map_appendable_iters<I, S, F, Proj, Out>
    constexpr auto append_to(Out &out) const -> void {
      constexpr auto shortest_insert = 8;
      auto func = f;
      auto project = proj;
      for (auto cur = it; cur != st; ++cur) {
        auto &&inner = meta::invoke(func, meta::invoke(project, *cur));
        auto first = iterators::begin(inner);
        const auto last = iterators::end(inner);
        if constexpr (concepts::flat_map_insertable_range<concepts::flat_mapped_t<I, F, Proj>, Out>) {
          if (last - first >= shortest_insert) {
            const auto *const data = std::to_address(first);
            out.insert(out.end(), data, data + (last - first));
            continue;
          }
        }
        for (; first != last; ++first) { out.push_back(*first); }
      }
    }
  };
}

namespace genex::views {
  /// Turns each element into a range, and joins those ranges together.
  struct flat_map_fn : pipe_closure {
    template <
      typename I, typename S, typename F, typename Proj = meta::identity>
    requires detail::concepts::flat_mappable_iters<I, S, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, F f, Proj proj = {}) const noexcept(
      SAFE_IMPL_CTOR(flat_map_view, I, S, F, Proj) and SAFE_MOVE(I) and
      SAFE_MOVE(S) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return detail::impl::flat_map_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename Rng, typename F, typename Proj = meta::identity>
    requires detail::concepts::flat_mappable_range<Rng, F, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, F f, Proj proj = {}) const noexcept(
      SAFE_CALL(decltype(iterators::iter_pair), Rng&) and
      SAFE_IMPL_CTOR(flat_map_view, iterator_t<Rng>, sentinel_t<Rng>, F, Proj) and
      SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      auto [first, last] = iterators::iter_pair(rng);
      return detail::impl::flat_map_view(
        std::move(first), std::move(last), std::move(f), std::move(proj));
    }

    template <typename F, typename Proj = meta::identity>
    requires closure_callable<F>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      F f, Proj proj = {}) const noexcept(
      SAFE_CTOR(flat_map_fn) and SAFE_MOVE(F) and SAFE_MOVE(Proj)) {
      return meta::bind_back(flat_map_fn{}, std::move(f), std::move(proj));
    }
  };

  export inline constexpr flat_map_fn flat_map{};
}
