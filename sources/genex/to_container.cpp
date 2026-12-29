module;
#include <genex/detail/macros.hpp>

export module genex.to_container;
export import genex.pipe;
import genex.concepts;
import genex.detail.sized_fill_iterator;
import genex.iterators.access;
import genex.iterators.iter_pair;
import std;

namespace genex {
  /// Whether a range constructor can size itself up front, in which case
  /// nothing here is going to be faster.
  template <typename Rng>
  concept range_constructor_sizes =
    std::same_as<iterator_t<Rng>, sentinel_t<Rng>> and
    std::derived_from<iter_category_t<iterator_t<Rng>>, std::forward_iterator_tag>;

  template <typename Out, typename Rng>
  concept reserve_pushable =
    has_member_size<Rng> and
    has_member_reserve<Out> and
    has_member_push_back<Out> and
    not range_constructor_sizes<Rng>;

  /// A view that knows a faster way to write itself out than being iterated
  /// over.
  template <typename Out, typename Rng>
  concept self_appending = requires(Rng &rng, Out &out) { rng.append_to(out); };

  template <typename Out, typename Rng>
  concept bulk_fillable =
    not self_appending<Out, Rng> and
    reserve_pushable<Out, Rng> and
    std::copy_constructible<iterator_t<Rng>> and
    std::constructible_from<
      Out, detail::sized_fill_iterator<iterator_t<Rng>>,
      detail::sized_fill_iterator<iterator_t<Rng>>>;

  template <typename Out, typename Rng>
  GENEX_INLINE constexpr auto bulk_fill(Rng &rng) -> Out {
    using fill_t = detail::sized_fill_iterator<iterator_t<Rng>>;
    const auto size = static_cast<std::ptrdiff_t>(rng.size());
    auto first = iterators::begin(rng);
    return Out(fill_t{{}, first, size}, fill_t{{}, first, 0});
  }

  template <typename Out, typename Rng>
  GENEX_INLINE constexpr auto self_append(Rng &rng) -> Out {
    auto out = Out();
    rng.append_to(out);
    return out;
  }

  /// Whether a container's own range constructor is the way to build it.
  template <typename Out, typename Rng>
  concept range_constructible =
    not self_appending<Out, Rng> and
    not reserve_pushable<Out, Rng> and
    std::copyable<range_value_t<Rng>> and
    requires(Rng &rng) { Out(iterators::begin(rng), iterators::end(rng)); };

  /// Builds a container from a range, by the fastest route that the two of them
  /// allow.
  template <typename Out, typename Rng>
  constexpr auto to_impl(Rng &rng) -> Out {
    auto out = Out();
    auto [first, last] = iterators::iter_pair(rng);
    if constexpr (has_member_reserve<Out>) {
      if constexpr (has_member_size<Rng>) {
        out.reserve(static_cast<std::size_t>(rng.size()));
      }
      else if constexpr (has_member_reserve_hint<Rng>) {
        out.reserve(static_cast<std::size_t>(rng.reserve_hint()));
      }
    }
    for (; first != last; ++first) {
      if constexpr (requires { out.push_back(*first); }) {
        out.push_back(*first);
      }
      else {
        out.insert(*first);
      }
    }
    return out;
  }

  template <typename Out, typename Rng>
  requires self_appending<Out, Rng>
  constexpr auto to_impl(Rng &rng) -> Out {
    return self_append<Out>(rng);
  }

  template <typename Out, typename Rng>
  requires bulk_fillable<Out, Rng>
  constexpr auto to_impl(Rng &rng) -> Out {
    return bulk_fill<Out>(rng);
  }

  template <typename Out, typename Rng>
  requires range_constructible<Out, Rng>
  constexpr auto to_impl(Rng &rng) -> Out {
    return Out(iterators::begin(rng), iterators::end(rng));
  }

  /// The container a template names for elements of type "T". Most take one
  /// argument, but a map takes the two halves of the pair it's being given.
  template <template <typename...> typename Out, typename T>
  struct to_element {
    using type = Out<T>;
  };

  template <template <typename...> typename Out, typename T>
  requires (not requires { typename Out<T>; }) and pair_like<T>
  struct to_element<Out, T> {
    using type = Out<
      std::remove_const_t<
        std::tuple_element_t<0, T>>, std::tuple_element_t<1, T>>;
  };

  template <template <typename...> typename Out>
  struct to_template_fn : pipe_closure {
    template <typename Rng>
    requires input_range<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(Rng &&rng) const {
      return to_impl<typename to_element<Out, range_value_t<Rng>>::type>(rng);
    }
  };

  template <typename Out>
  struct to_type_fn : pipe_closure {
    template <typename Rng>
    requires input_range<Rng>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(Rng &&rng) const -> Out {
      return to_impl<Out>(rng);
    }
  };

  export template <template <typename...> typename Out>
  [[nodiscard]] GENEX_INLINE constexpr auto to() -> to_template_fn<Out> {
    return {};
  }

  export template <typename Out>
  [[nodiscard]] GENEX_INLINE constexpr auto to() -> to_type_fn<Out> {
    return {};
  }
}
