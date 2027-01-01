module;
#include <genex/detail/macros.hpp>

export module genex.actions.unique;
export import genex.pipe;
import genex.actions.erase;
import genex.concepts;
import genex.detail.block_test;
import genex.detail.branch_sample;
import genex.detail.partition_impl;
import genex.iterators.access;
import genex.meta;
import genex.operations.cmp;
import std;

namespace genex::actions::detail::concepts {
  template <typename Rng, typename Comp, typename Proj>
  concept uniqueable_range =
    forward_range<Rng> and
    has_member_erase<Rng> and
    indirectly_comparable<iterator_t<Rng>, iterator_t<Rng>, Comp, Proj, Proj>;

  /// Whether what's kept can be moved along over what isn't, to be erased all at
  /// once. Otherwise, as in a @c std::multiset, each has to be erased as it's found.
  template <typename Rng, typename Comp, typename Proj>
  concept permutably_uniqueable_range =
    uniqueable_range<Rng, Comp, Proj> and
    permutable<iterator_t<Rng>>;

  /// Whether each element can be compared to the one before it, rather than to
  /// the last one kept, which lets a block be compared at once. That's the same
  /// thing for plain values that are equal, but not for any comparison.
  template <typename Rng, typename Comp, typename Proj>
  concept block_uniqueable_range =
    permutably_uniqueable_range<Rng, Comp, Proj> and
    genex::detail::block_testable_elements<iterator_t<Rng>> and
    std::same_as<Comp, operations::eq> and
    std::same_as<Proj, meta::identity>;
}

namespace genex::actions::detail {
  /// Moves what's kept from "first" onwards to after "kept", leaving "first" at
  /// the end. As in "keep_if", a sample decides whether each stretch branches on
  /// the comparison or always writes. Always writing costs more here, as each
  /// comparison waits for the one before to pick what's kept, so it takes more
  /// to choose it, and samples go the way the last stretch did.
  template <typename I, typename Comp, typename Proj>
  constexpr auto unique_cheap(
    I &kept, I &first, const I last, Comp &comp, Proj &proj) -> void {
    using diff_t = iter_difference_t<I>;
    constexpr auto hard_flips = 16;

    const auto branching_step = [&] -> bool {
      const bool keep = not meta::invoke(
        comp, meta::invoke(proj, *kept), meta::invoke(proj, *first));
      if (keep) { *++kept = *first; }
      ++first;
      return keep;
    };

    // The element after "kept" has been moved along or removed already, or is
    // the one being looked at, so it can always be written to.
    iter_value_t<I> kept_value = *kept;
    const auto writing_step = [&] -> bool {
      iter_value_t<I> value = *first;
      const bool keep = not meta::invoke(
        comp, meta::invoke(proj, kept_value), meta::invoke(proj, value));
      kept[1] = value;
      kept += keep;
      kept_value = keep ? value : kept_value;
      ++first;
      return keep;
    };

    const auto sample = [&](const auto &step) -> int {
      const auto count = std::min(last - first, diff_t{branch_sample_size});
      auto mask = std::uint64_t{0};
      for (auto i = diff_t{0}; i < count; ++i) {
        mask |= static_cast<std::uint64_t>(step()) << i;
      }
      return count_flips(mask, count);
    };

    auto always_write = false;
    while (first != last) {
      const auto flips = always_write ? sample(writing_step) : sample(branching_step);
      always_write = flips >= hard_flips;

      const auto stop = first + std::min(last - first, diff_t{branch_stretch_size});
      if (always_write) {
        kept_value = *kept;
        while (first != stop) { writing_step(); }
      }
      else {
        while (first != stop) { branching_step(); }
      }
    }
  }
}

namespace genex::actions {
  struct unique_fn : pipe_closure {
    template <
      typename Rng, typename Comp = operations::eq,
      typename Proj = meta::identity>
    requires detail::concepts::uniqueable_range<Rng, Comp, Proj>
    constexpr auto operator()(
      Rng &&rng, Comp comp = {}, Proj proj = {}) const -> Rng {
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);
      if (first == last) { return std::forward<Rng>(rng); }

      auto kept = first;
      for (++first; first != last;) {
        if (meta::invoke(comp, meta::invoke(proj, *kept), meta::invoke(proj, *first))) {
          first = actions::erase(rng, first);
          last = iterators::end(rng);
        }
        else {
          kept = first;
          ++first;
        }
      }
      return std::forward<Rng>(rng);
    }

    template <
      typename Rng, typename Comp = operations::eq,
      typename Proj = meta::identity>
    requires detail::concepts::permutably_uniqueable_range<Rng, Comp, Proj>
    constexpr auto operator()(
      Rng &&rng, Comp comp = {}, Proj proj = {}) const -> Rng {
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);
      if (first == last) { return std::forward<Rng>(rng); }

      auto kept = first;
      for (++first; first != last; ++first) {
        if (meta::invoke(comp, meta::invoke(proj, *kept), meta::invoke(proj, *first))) { break; }
        kept = first;
      }
      if (first == last) { return std::forward<Rng>(rng); }

      ++first;
      if constexpr (algorithms::detail::cheap_elements<iterator_t<Rng>>) {
        detail::unique_cheap(kept, first, last, comp, proj);
      }
      for (; first != last; ++first) {
        if (not meta::invoke(comp, meta::invoke(proj, *kept), meta::invoke(proj, *first))) {
          *++kept = std::move(*first);
        }
      }
      rng.erase(++kept, std::move(last));
      return std::forward<Rng>(rng);
    }

    template <
      typename Rng, typename Comp = operations::eq,
      typename Proj = meta::identity>
    requires detail::concepts::block_uniqueable_range<Rng, Comp, Proj>
    constexpr auto operator()(
      Rng &&rng, Comp = {}, Proj = {}) const -> Rng {
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);
      if (first == last) { return std::forward<Rng>(rng); }

      auto dest = genex::detail::compact_blocks(
        ++first, last,
        [](const auto it) -> bool { return not (it[-1] == *it); });
      rng.erase(std::move(dest), std::move(last));
      return std::forward<Rng>(rng);
    }

    template <typename Comp = operations::eq, typename Proj = meta::identity>
    requires closure_callable<Comp>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Comp comp, Proj proj = {}) const noexcept(
      SAFE_CTOR(unique_fn) and SAFE_MOVE(Comp) and SAFE_MOVE(Proj)) {
      return meta::bind_back(unique_fn{}, std::move(comp), std::move(proj));
    }
  };

  export inline constexpr unique_fn unique{};
}
