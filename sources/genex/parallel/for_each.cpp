module;
#include <genex/detail/macros.hpp>

export module genex.parallel.for_each;
export import genex.parallel.params;
export import genex.pipe;
import genex.concepts;
import genex.detail.thread_pool;
import genex.detail.worker_count;
import genex.iterators.iter_pair;
import genex.meta;
import std;

namespace genex::parallel::detail::concepts {
  template <typename I, typename S, typename F>
  concept par_for_eachable_iters =
    std::random_access_iterator<I> and
    std::sized_sentinel_for<S, I> and
    std::copy_constructible<F> and
    std::invocable<F&, iter_reference_t<I>>;

  template <typename Rng, typename F>
  concept par_for_eachable_range =
    random_access_range<Rng> and
    sized_range<Rng> and
    par_for_eachable_iters<iterator_t<Rng>, sentinel_t<Rng>, F>;
}

namespace genex::parallel::detail::impl {
  /// How many chunks to cut for each thread. More of them even out work that's
  /// slower in some places than others, but each takes a moment to claim.
  inline constexpr auto chunks_per_worker = std::size_t(8);

  /// Each worker has its own copy of the function, so that one with state isn't
  /// shared between threads, and its own place to leave an exception.
  template <typename F>
  struct worker_slot {
    F f;
    std::exception_ptr error = nullptr;
    std::size_t error_chunk = 0;
  };

  template <typename I, typename F>
  auto for_each_chunk(I first, const I last, F &f) -> void {
    for (; first != last; ++first) { meta::invoke(f, *first); }
  }

  template <typename I, typename S, typename F>
    requires concepts::par_for_eachable_iters<I, S, F>
  auto do_for_each(I first, S last, F f, const params p) -> void {
    using diff_t = iter_difference_t<I>;

    const auto total = last - first;
    if (total <= 0) { return; }

    const auto workers = static_cast<diff_t>(worker_count(static_cast<std::size_t>(total), p));
    if (workers <= 1) { return for_each_chunk(first, first + total, f); }

    // Spread the remainder over the leading chunks so no two differ in size by
    // more than one, matching how "views::divide" cuts a range. lo(chunks) ==
    // total, so the chunks exactly tile the input.
    const auto chunks = std::min(
      total, workers * static_cast<diff_t>(chunks_per_worker));
    const auto base = total / chunks;
    const auto rem = total % chunks;
    const auto lo = [&first, base, rem](const diff_t i) -> I {
      return first + i * base + (i < rem ? i : rem);
    };

    // The copies are all made here, as copying the function isn't necessarily
    // safe to do from several threads at once.
    auto slots = std::vector<worker_slot<F>>();
    slots.reserve(static_cast<std::size_t>(workers));
    for (auto i = diff_t{0}; i < workers; ++i) { slots.emplace_back(f); }

    // Every worker takes chunks from here until there are none left, except that
    // the calling thread always has the first. It's apart from everything else
    // as it's written to so often.
    alignas(64) auto next_chunk = std::atomic<diff_t>(1);

    const auto run_worker = [&](const std::size_t i) noexcept -> void {
      auto &slot = slots[i];
      auto chunk = diff_t{0};
      try {
        // Working on a local keeps workers from sharing a cache line.
        auto local = std::move(slot.f);
        if (i != 0) { chunk = next_chunk.fetch_add(1, std::memory_order_relaxed); }
        while (chunk < chunks) {
          for_each_chunk(lo(chunk), lo(chunk + 1), local);
          chunk = next_chunk.fetch_add(1, std::memory_order_relaxed);
        }
      }
      catch (...) {
        slot.error = std::current_exception();
        slot.error_chunk = static_cast<std::size_t>(chunk);
      }
    };

    using run_worker_t = decltype(run_worker);
    detail::run_on_pool(
      slots.size(),
      [](void *const context, const std::size_t i) -> void {
        (*static_cast<run_worker_t*>(context))(i);
      },
      const_cast<void*>(static_cast<const void*>(&run_worker)));

    // A worker stops at its first exception, and leaves the other chunks to the
    // rest. They're claimed in order, so the earliest one to throw always runs,
    // and which exception is thrown doesn't depend on timing.
    const worker_slot<F> *failed = nullptr;
    for (const auto &slot : slots) {
      if (slot.error == nullptr) { continue; }
      if (failed == nullptr or slot.error_chunk < failed->error_chunk) {
        failed = &slot;
      }
    }
    if (failed != nullptr) { std::rethrow_exception(failed->error); }
  }
}

namespace genex::parallel {
  struct for_each_fn : pipe_closure {
    template <typename I, typename S, typename F>
    requires detail::concepts::par_for_eachable_iters<I, S, F>
    GENEX_INLINE auto operator()(
      I first, S last, F f, const params p = {}) const -> void {
      detail::impl::do_for_each(std::move(first), std::move(last), std::move(f), p);
    }

    template <typename Rng, typename F>
    requires detail::concepts::par_for_eachable_range<Rng, F>
    GENEX_INLINE auto operator()(
      Rng &&rng, F f, const params p = {}) const -> void {
      auto [first, last] = iterators::iter_pair(rng);
      detail::impl::do_for_each(std::move(first), std::move(last), std::move(f), p);
    }

    template <typename F>
    requires closure_callable<F>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      F f, const params p = {}) const noexcept(
      SAFE_CTOR(for_each_fn) and SAFE_MOVE(F)) {
      return meta::bind_back(for_each_fn{}, std::move(f), p);
    }
  };

  export inline constexpr for_each_fn for_each{};
}
