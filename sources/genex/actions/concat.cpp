module;
#include <genex/detail/macros.hpp>

export module genex.actions.concat;
export import genex.pipe;
import genex.actions.insert;
import genex.concepts;
import genex.detail.range_closure;
import genex.detail.sized_fill_iterator;
import genex.detail.sized_slice;
import genex.iterators.access;
import genex.iterators.distance;
import std;

namespace genex::actions::detail {
  /// Whether concatenating this range is the last use of its elements.
  template <typename Rng>
  inline constexpr bool moves_elems =
    not (std::is_lvalue_reference_v<Rng> or non_dangling_range<Rng>);

  template <typename Rng>
  using concat_source_t = std::conditional_t<
    moves_elems<Rng>, std::move_iterator<iterator_t<Rng>>, iterator_t<Rng>>;
}

namespace genex::actions::detail::concepts {
  template <typename... Rngs>
  concept concatenatable_range =
    sizeof...(Rngs) > 0 and
    (input_range<Rngs> and ...) and
    requires { typename std::common_type_t<range_value_t<Rngs>...>; };

  /// Whether the whole range can go in one call. Knowing it up front means one
  /// allocation and one copy, instead of one insert per element.
  template <typename Rng1, typename Rng2>
  concept bulk_concatenatable_range =
    concatenatable_range<Rng1, Rng2> and
    std::same_as<iterator_t<Rng2>, sentinel_t<Rng2>> and
    std::derived_from<iter_category_t<iterator_t<Rng2>>, std::forward_iterator_tag> and
    requires(Rng1 &rng1, concat_source_t<Rng2> source) {
      rng1.insert(iterators::end(rng1), source, source);
    };

  /// Whether a range's size is there to be had, without walking the range.
  template <typename Rng>
  concept known_size_range =
    (std::forward_iterator<iterator_t<Rng>> and
     std::sized_sentinel_for<sentinel_t<Rng>, iterator_t<Rng>>) or
    genex::detail::sized_container<Rng>;

  /// Whether the whole range can go in one call after all, given its size. Its
  /// iterators don't show it themselves, as with a view that returns prvalues.
  template <typename Rng1, typename Rng2>
  concept sized_concatenatable_range =
    concatenatable_range<Rng1, Rng2> and
    not bulk_concatenatable_range<Rng1, Rng2> and
    not moves_elems<Rng2> and
    std::forward_iterator<iterator_t<Rng2>> and
    known_size_range<Rng2> and
    has_member_reserve<Rng1> and
    requires(
      Rng1 &rng1,
      genex::detail::sized_fill_iterator<iterator_t<Rng2>> source) {
      rng1.insert(iterators::end(rng1), source, source);
    };

  /// A container that says how much room it has, and can be given more.
  template <typename Rng>
  concept growable_range =
    has_member_size<Rng> and
    has_member_reserve<Rng> and
    requires(Rng &rng) { rng.capacity(); rng.max_size(); };
}

namespace genex::actions::detail {
  /// How many elements a range has, or 0 if finding out means walking it.
  template <typename Rng>
  GENEX_INLINE constexpr auto known_size(Rng &rng) -> std::size_t {
    if constexpr (not concepts::known_size_range<Rng>) { return 0uz; }
    else if constexpr (genex::detail::sized_container<Rng>) {
      return static_cast<std::size_t>(rng.size());
    }
    else { return static_cast<std::size_t>(iterators::distance(rng)); }
  }

  /// Makes room for all of these at once. When it has to grow it at least
  /// doubles, as making only just enough room would mean that concatenating in
  /// a loop moves every element every time.
  template <typename Rng1, typename... Rngs>
  constexpr auto reserve_for(Rng1 &rng1, Rngs &... rngs) -> void {
    if constexpr (concepts::growable_range<Rng1>) {
      const auto size = static_cast<std::size_t>(rng1.size());
      const auto capacity = static_cast<std::size_t>(rng1.capacity());
      const auto needed = (size + ... + detail::known_size(rngs));
      if (needed > capacity) {
        const auto doubled = std::min(
          capacity * 2, static_cast<std::size_t>(rng1.max_size()));
        rng1.reserve(std::max(needed, doubled));
      }
    }
  }
}

namespace genex::actions {
  struct concat_fn : pipe_closure {
    /// Todo: Bulk insertion needs to use actions::insert for emplace/push?
    /// Overload for ranges that don't have a bulk "insert" overload, requiring
    /// one-by-one element insertion. Only applicable for 2 ranges.
    template <typename Rng1, typename Rng2>
    requires detail::concepts::concatenatable_range<Rng1, Rng2>
    constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2) const -> Rng1 {
      for (auto &&x : rng2) {
        if constexpr (detail::moves_elems<Rng2>) {
          rng1 |= actions::insert(iterators::end(rng1), std::move(x));
        }
        else {
          using X = decltype(x);
          rng1 |= actions::insert(iterators::end(rng1), std::forward<X>(x));
        }
      }
      return std::forward<Rng1>(rng1);
    }

    /// Overload for ranges that have a bulk "insert" overload, simplifying
    /// chaining of different actions. Only applicable for 2 ranges.
    template <typename Rng1, typename Rng2>
    requires detail::concepts::bulk_concatenatable_range<Rng1, Rng2>
    GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2) const -> Rng1 {
      using Source = detail::concat_source_t<Rng2>;
      rng1.insert(
        iterators::end(rng1),
        Source(iterators::begin(rng2)),
        Source(iterators::end(rng2)));
      return std::forward<Rng1>(rng1);
    }

    /// Overload for ranges that can only be bulk inserted once their size has
    /// been worked out for the container.
    template <typename Rng1, typename Rng2>
    requires detail::concepts::sized_concatenatable_range<Rng1, Rng2>
    GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2) const -> Rng1 {
      using fill_t = genex::detail::sized_fill_iterator<iterator_t<Rng2>>;
      const auto size = static_cast<std::ptrdiff_t>(detail::known_size(rng2));
      auto first = iterators::begin(rng2);
      rng1.insert(
        iterators::end(rng1), fill_t{{}, first, size}, fill_t{{}, first, 0});
      return std::forward<Rng1>(rng1);
    }

    /// Overload for ranges that can route into any of the more specialised
    /// concat overloads, for any number of ranges.
    template <typename Rng1, typename Rng2, typename... Rngs>
    requires (
      detail::concepts::concatenatable_range<Rng1, Rng2, Rngs...>
      and sizeof...(Rngs) > 0)
    GENEX_INLINE constexpr auto operator()(
      Rng1 &&rng1, Rng2 &&rng2, Rngs &&... rngs) const -> Rng1 {
      detail::reserve_for(rng1, rng2, rngs...);
      (*this)(rng1, std::forward<Rng2>(rng2));
      return (*this)(std::forward<Rng1>(rng1), std::forward<Rngs>(rngs)...);
    }

    /// Form a bound call to this "concat" action when only one range is
    /// provided.
    template <typename Rng2>
    requires detail::concepts::concatenatable_range<Rng2>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Rng2 &&rng2) const {
      return genex::detail::bind_range_back(
        concat_fn{}, std::forward<Rng2>(rng2));
    }
  };

  /// The "concat" action concatenates from another range into this one. Used as
  /// "genex::actions::concat(self, that)". The ranges themselves must be an
  /// input range with common element types.
  export inline constexpr concat_fn concat{};
}
