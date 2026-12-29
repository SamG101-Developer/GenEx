module;
#include <genex/detail/macros.hpp>

// GCC can vectorize a loop that stops early by itself, given SSE4.1.
#if defined(__GNUC__) && !defined(__clang__) && defined(__SSE4_1__)
#define GENEX_VECTORIZES_EARLY_EXIT true
#else
#define GENEX_VECTORIZES_EARLY_EXIT false
#endif

export module genex.algorithms.find;
import genex.concepts;
import genex.detail.algorithm_concepts;
import genex.detail.libc_scan;
import genex.iterators.iter_pair;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::algorithms::detail::concepts {
  template <typename Rng, typename E, typename Proj>
  concept findable_range =
    input_range<Rng> and
    findable_iters<iterator_t<Rng>, sentinel_t<Rng>, E, Proj>;

  template <typename I, typename S, typename E, typename Proj>
  concept libc_findable_iters =
    findable_iters<I, S, E, Proj> and
    genex::detail::libc_find_usable<I, S, E, Proj>;

  template <typename I, typename S, typename E, typename Proj>
  concept libc_findable_as_iters =
    findable_iters<I, S, E, Proj> and
    std::integral<std::remove_cvref_t<E>> and
    not std::same_as<std::remove_cvref_t<E>, iter_value_t<I>> and
    genex::detail::libc_find_usable<I, S, iter_value_t<I>, Proj>;

  /// Values that libc can't search for, but that the compiler can compare
  /// several of at once. SSE2 has no comparison for 64-bit integers, so they
  /// gain nothing from this.
  template <typename T, typename E>
  concept block_findable_value =
    not genex::detail::libc_findable_value<T> and
    ((std::integral<T> and std::integral<E> and sizeof(T) == 2) or
     (std::floating_point<T> and std::is_arithmetic_v<E> and
      (sizeof(T) == 4 or sizeof(T) == 8)));

  /// Whether the compiler needs the help. Where comparing converts an element
  /// to something wider, it always does.
  template <typename T, typename E>
  concept block_find_worthwhile =
    not GENEX_VECTORIZES_EARLY_EXIT or
    (std::floating_point<T> and sizeof(std::common_type_t<T, E>) > sizeof(T));

  template <typename I, typename S, typename E, typename Proj>
  concept block_findable_iters =
    findable_iters<I, S, E, Proj> and
    std::same_as<Proj, meta::identity> and
    genex::detail::libc_scannable_iters<I, S, iter_value_t<I>> and
    block_findable_value<iter_value_t<I>, std::remove_cvref_t<E>> and
    block_find_worthwhile<iter_value_t<I>, std::remove_cvref_t<E>>;
}

namespace genex::algorithms::detail::impl {
  template <typename I, typename S, typename E, typename Proj>
  GENEX_INLINE constexpr auto find_by_element(I first, S last, E &elem, Proj &proj) -> I {
    for (; first != last; ++first) {
      if (meta::invoke(proj, *first) == elem) { break; }
    }
    return first;
  }

  template <typename I, typename S, typename E, typename Proj>
  requires concepts::findable_iters<I, S, E, Proj>
  constexpr auto do_find(I first, S last, E &&elem, Proj proj) -> I {
    return find_by_element(std::move(first), std::move(last), elem, proj);
  }

  // libc can't be called at compile time, which needs the elements comparing.
  template <typename I, typename S, typename E, typename Proj>
  requires concepts::libc_findable_iters<I, S, E, Proj>
  constexpr auto do_find(I first, S last, E &&elem, Proj proj) -> I {
    if consteval {
      return find_by_element(std::move(first), std::move(last), elem, proj);
    }
    else {
      return genex::detail::libc_find_iters(std::move(first), last, elem);
    }
  }

  /// An integer of another type can only equal the one element value that it
  /// converts to, and only if that still equals it.
  template <typename I, typename S, typename E, typename Proj>
  requires concepts::libc_findable_as_iters<I, S, E, Proj>
  constexpr auto do_find(I first, S last, E &&elem, Proj proj) -> I {
    if consteval {
      return find_by_element(std::move(first), std::move(last), elem, proj);
    }
    else {
      const auto value = static_cast<iter_value_t<I>>(elem);
      if (not (value == elem)) { return first + (last - first); }
      return genex::detail::libc_find_iters(std::move(first), last, value);
    }
  }

  /// Compares a block at a time without stopping part way through, which is
  /// what lets the compiler vectorize it, and only then looks for where in the
  /// block the match was. The first few elements are checked one by one, so an
  /// early match doesn't pay for a whole block.
  template <typename T, typename E>
  auto find_by_block(
    const T *first, const T *const last, const E value) noexcept -> const T* {
    // As wide as an element, so the results line up with the comparisons.
    using hits_t = std::conditional_t<
      sizeof(T) == 2, std::uint16_t,
      std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>>;
    constexpr auto head = 8z;
    constexpr auto block = sizeof(T) == 2 ? 64z : 32z;

    const auto *const head_end = first + std::min(last - first, head);
    for (; first != head_end; ++first) {
      if (*first == value) { return first; }
    }
    while (last - first >= block) {
      auto hits = hits_t{0};
      for (auto i = 0z; i < block; ++i) {
        hits |= static_cast<hits_t>(first[i] == value);
      }
      if (hits != 0) { break; }
      first += block;
    }
    for (; first != last; ++first) {
      if (*first == value) { break; }
    }
    return first;
  }

  // The elements after a match may not be initialised, which isn't allowed to
  // be read at compile time.
  template <typename I, typename S, typename E, typename Proj>
  requires concepts::block_findable_iters<I, S, E, Proj>
  constexpr auto do_find(I first, S last, E &&elem, Proj proj) -> I {
    if consteval {
      return find_by_element(std::move(first), std::move(last), elem, proj);
    }
    else {
      using value_t = iter_value_t<I>;
      const value_t *const data = std::to_address(first);
      const auto size = last - first;
      const auto position = [&](const auto value) {
        return first + (find_by_block(data, data + size, value) - data);
      };
      if constexpr (std::integral<value_t>) {
        const auto value = static_cast<value_t>(elem);
        return value == elem ? position(value) : first + size;
      }
      else { return position(std::remove_cvref_t<E>(elem)); }
    }
  }
}

namespace genex {
  struct find_fn {
    template <typename I, typename S, typename E, typename Proj = meta::identity>
    requires algorithms::detail::concepts::findable_iters<I, S, E, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      I first, S last, E &&elem, Proj proj = {}) const -> I {
      return algorithms::detail::impl::do_find(
        std::move(first), std::move(last),
        std::forward<E>(elem), std::move(proj));
    }

    template <typename Rng, typename E, typename Proj = meta::identity>
    requires algorithms::detail::concepts::findable_range<Rng, E, Proj>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng &&rng, E &&elem, Proj proj = {}) const -> borrowed_iterator_t<Rng> {
      auto [first, last] = iterators::iter_pair(rng);
      return algorithms::detail::impl::do_find(
        std::move(first), std::move(last),
        std::forward<E>(elem), std::move(proj));
    }
  };

  export inline constexpr find_fn find{};
}
