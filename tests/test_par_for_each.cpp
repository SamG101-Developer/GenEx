#include <gtest/gtest.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <list>
#include <mutex>
#include <numeric>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

import genex.parallel.for_each;
import genex.views.filter;
import genex.views.transform;

using genex::parallel::params;

TEST(GenexParallelForEach, EmptyInput) {
  auto vec = std::vector<int>{};

  genex::parallel::for_each(vec, [](int &x) { ++x; }, params{.threads = 4, .threshold = 0});
  EXPECT_TRUE(vec.empty());
}

TEST(GenexParallelForEach, MutatesInPlace) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5, 6};

  genex::parallel::for_each(vec, [](int &x) { x *= 2; }, params{.threads = 3, .threshold = 0});
  EXPECT_EQ(vec, (std::vector{0, 2, 4, 6, 8, 10, 12}));
}

TEST(GenexParallelForEach, VisitsEveryElementExactlyOnce) {
  for (const auto threads : {1uz, 2uz, 3uz, 4uz, 8uz}) {
    for (const auto size : {1uz, 7uz, 64uz, 1'000uz, 1'001uz}) {
      auto vec = std::vector(size, 0);

      genex::parallel::for_each(vec, [](int &x) { ++x; }, params{.threads = threads, .threshold = 0});
      EXPECT_EQ(vec, std::vector(size, 1)) << "threads=" << threads << " size=" << size;
    }
  }
}

TEST(GenexParallelForEach, SumsThroughAnAtomic) {
  auto vec = std::vector<int>(1'001);
  std::iota(vec.begin(), vec.end(), 0);

  auto total = std::atomic<long long>{0};
  genex::parallel::for_each(vec, [&total](const int x) { total += x; }, params{.threads = 7, .threshold = 0});
  EXPECT_EQ(total.load(), 1'000LL * 1'001 / 2);
}

TEST(GenexParallelForEach, SingleThreadRunsSerially) {
  auto vec = std::vector(1'000, 0);

  genex::parallel::for_each(vec, [](int &x) { ++x; }, params{.threads = 1, .threshold = 0});
  EXPECT_EQ(vec, std::vector(1'000, 1));
}

TEST(GenexParallelForEach, BelowThresholdStaysOnTheCallingThread) {
  auto vec = std::vector(100, 0);

  const auto self = std::this_thread::get_id();
  auto off_thread = std::atomic{false};
  genex::parallel::for_each(vec, [&](int &x) {
    ++x;
    if (std::this_thread::get_id() != self) { off_thread = true; }
  }, params{.threads = 4});

  EXPECT_FALSE(off_thread.load());
  EXPECT_EQ(vec, std::vector(100, 1));
}

TEST(GenexParallelForEach, MoreThreadsThanElements) {
  auto vec = std::vector{0, 1, 2};

  genex::parallel::for_each(vec, [](int &x) { ++x; }, params{.threads = 64, .threshold = 0});
  EXPECT_EQ(vec, (std::vector{1, 2, 3}));
}

// The calling thread could finish quick work before any other wakes, so each chunk waits until they've all started.
TEST(GenexParallelForEach, ActuallyUsesMultipleThreads) {
  auto vec = std::vector{0, 1, 2, 3};
  auto ids = std::vector<std::thread::id>(vec.size());
  auto started = std::atomic{0};
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);

  genex::parallel::for_each(vec, [&](const int x) {
    ids[static_cast<std::size_t>(x)] = std::this_thread::get_id();
    ++started;
    while (started < 4 and std::chrono::steady_clock::now() < deadline) { std::this_thread::yield(); }
  }, params{.threads = 4, .threshold = 0});

  EXPECT_EQ(started.load(), 4);
  EXPECT_EQ(ids[0], std::this_thread::get_id());
  EXPECT_EQ(std::set<std::thread::id>(ids.begin(), ids.end()).size(), 4uz);
}

TEST(GenexParallelForEach, KeepsItsThreadsBetweenCalls) {
  auto vec = std::vector(64, 0);
  auto mutex = std::mutex();
  auto ids = std::set<std::thread::id>();
  for (auto i = 0; i < 200; ++i) {
    genex::parallel::for_each(vec, [&](int &x) {
      ++x;
      const auto lock = std::scoped_lock(mutex);
      ids.insert(std::this_thread::get_id());
    }, params{.threads = 4, .threshold = 0});
  }
  EXPECT_EQ(vec, std::vector(64, 200));

  // The other tests can have made the pool bigger than this one needs, but new threads each time would be 600.
  EXPECT_LE(ids.size(), 64uz);
}

TEST(GenexParallelForEach, Nested) {
  auto grid = std::vector(16, std::vector(100, 0));
  constexpr auto split = params{.threads = 8, .threshold = 0};
  for (auto i = 0; i < 50; ++i) {
    genex::parallel::for_each(grid, [split](std::vector<int> &row) {
      genex::parallel::for_each(row, [](int &x) { ++x; }, split);
    }, split);
  }
  EXPECT_EQ(grid, std::vector(16, std::vector(100, 50)));
}

TEST(GenexParallelForEach, FromSeveralThreadsAtOnce) {
  auto vecs = std::vector(6, std::vector(500, 0));
  {
    auto callers = std::vector<std::jthread>();
    for (auto &vec : vecs) {
      callers.emplace_back([&vec] {
        for (auto i = 0; i < 100; ++i) {
          genex::parallel::for_each(vec, [](int &x) { ++x; }, params{.threads = 5, .threshold = 0});
        }
      });
    }
  }
  EXPECT_EQ(vecs, std::vector(6, std::vector(500, 100)));
}

TEST(GenexParallelForEach, UsableAfterAnException) {
  auto vec = std::vector(100, 0);
  constexpr auto split = params{.threads = 4, .threshold = 0};
  for (auto i = 0; i < 20; ++i) {
    EXPECT_THROW(
      genex::parallel::for_each(vec, [](int &) { throw std::runtime_error("boom"); }, split), std::runtime_error);
    genex::parallel::for_each(vec, [](int &x) { ++x; }, split);
  }
  EXPECT_EQ(vec, std::vector(100, 20));
}

// Which exception comes out goes by position, not by which was thrown first.
TEST(GenexParallelForEach, ThrowsTheEarliestException) {
  auto vec = std::vector<int>(1'000);
  std::iota(vec.begin(), vec.end(), 0);
  for (const auto first_bad : {0, 1, 500, 999}) {
    for (auto i = 0; i < 50; ++i) {
      auto caught = -1;
      try {
        genex::parallel::for_each(
          vec, [first_bad](const int x) { if (x >= first_bad) { throw x; } }, params{.threads = 4, .threshold = 0});
      }
      catch (const int x) { caught = x; }
      EXPECT_EQ(caught, first_bad);
    }
  }
}

// One worker stopping leaves its share of the range to the others, other than the rest of the chunk it was in.
TEST(GenexParallelForEach, TheRestIsStillVisitedAfterAnException) {
  auto vec = std::vector(1'000, 0);
  EXPECT_THROW(
    genex::parallel::for_each(vec, [&vec](int &x) {
      if (&x == vec.data()) { throw std::runtime_error("boom"); }
      ++x;
    }, params{.threads = 2, .threshold = 0}),
    std::runtime_error);

  // Two threads make 16 chunks of 62 or 63 elements.
  EXPECT_EQ(std::count(vec.begin(), vec.begin() + 63, 0), 63);
  EXPECT_EQ(std::count(vec.begin() + 63, vec.end(), 1), 1'000 - 63);
}

// The slow elements are all at the end, where one chunk for each thread would leave them all to one thread.
TEST(GenexParallelForEach, SharesOutUnevenWork) {
  auto vec = std::vector<int>(64);
  std::iota(vec.begin(), vec.end(), 0);
  auto mutex = std::mutex();
  auto slow_ids = std::set<std::thread::id>();
  genex::parallel::for_each(vec, [&](const int x) {
    if (x < 48) { return; }
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    const auto lock = std::scoped_lock(mutex);
    slow_ids.insert(std::this_thread::get_id());
  }, params{.threads = 4, .threshold = 0});
  EXPECT_GT(slow_ids.size(), 1uz);
}

// Each worker counts for itself, so with 4 of them no count comes up more than 4 times, and the function passed in is
// left as it was.
TEST(GenexParallelForEach, EachWorkerHasItsOwnFunction) {
  auto vec = std::vector(1'000, 0);
  auto count = [n = 0](int &x) mutable { x = ++n; };
  genex::parallel::for_each(vec, count, params{.threads = 4, .threshold = 0});
  const auto workers = std::count(vec.begin(), vec.end(), 1);
  EXPECT_GE(workers, 1);
  EXPECT_LE(workers, 4);
  for (auto i = 1; i <= 1'000; ++i) { EXPECT_LE(std::count(vec.begin(), vec.end(), i), workers); }

  auto x = 0;
  count(x);
  EXPECT_EQ(x, 1);
}

TEST(GenexParallelForEach, IterInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5};

  genex::parallel::for_each(vec.begin(), vec.end(), [](int &x) { ++x; }, params{.threads = 2, .threshold = 0});
  EXPECT_EQ(vec, (std::vector{1, 2, 3, 4, 5, 6}));
}

TEST(GenexParallelForEach, PipeInput) {
  auto vec = std::vector{0, 1, 2, 3, 4, 5};

  vec | genex::parallel::for_each([](int &x) { ++x; }, params{.threads = 2, .threshold = 0});
  EXPECT_EQ(vec, (std::vector{1, 2, 3, 4, 5, 6}));
}

TEST(GenexParallelForEach, PipeInputDefaultParams) {
  auto vec = std::vector{0, 1, 2, 3};

  vec | genex::parallel::for_each([](int &x) { ++x; });
  EXPECT_EQ(vec, (std::vector{1, 2, 3, 4}));
}

TEST(GenexParallelForEach, TransformViewInput) {
  auto vec = std::vector<int>(1'000);
  std::iota(vec.begin(), vec.end(), 0);

  auto total = std::atomic<long long>{0};
  vec
    | genex::views::transform([](const int x) { return x * 2; })
    | genex::parallel::for_each([&total](const int x) { total += x; }, params{.threads = 4, .threshold = 0});

  EXPECT_EQ(total.load(), 2 * (999LL * 1'000 / 2));
}

TEST(GenexParallelForEach, ExceptionPropagates) {
  auto vec = std::vector(1'000, 0);

  EXPECT_THROW(
    genex::parallel::for_each(vec, [](int &x) {
      ++x;
      throw std::runtime_error("boom");
      }, params{.threads = 4, .threshold = 0}),
    std::runtime_error);
}

TEST(GenexParallelForEach, EveryWorkerStopsAtItsFirstException) {
  auto vec = std::vector(1'000, 0);

  // Each of the 4 workers stops at its first exception, having marked exactly one element.
  auto visited = std::atomic{0};
  try {
    genex::parallel::for_each(vec, [&visited](int &) {
      ++visited;
      throw std::runtime_error("boom");
    }, params{.threads = 4, .threshold = 0});
  }
  catch (const std::runtime_error &) {
  }
  EXPECT_EQ(visited.load(), 4);
}

// Ranges that cannot be split in O(1) are rejected outright rather than silently falling back to a serial walk.
// The check goes through a concept rather than a bare `static_assert(not requires ...)`: a requires-expression
// outside a template is evaluated eagerly, so the failed overload resolution would be a hard error instead of an
// unsatisfied requirement.
namespace {
  struct noop_ref {
    auto operator()(int &) const -> void {
    }
  };

  struct noop_val {
    auto operator()(int) const -> void {
    }
  };

  struct positive {
    auto operator()(const int x) const -> bool { return x > 0; }
  };

  template <typename Rng, typename F>
  concept par_for_eachable = requires(Rng &rng, F f)
  {
    genex::parallel::for_each(rng, f);
  };

  using filtered = decltype(std::declval<std::vector<int>&>() | genex::views::filter(positive{}));
  using transformed = decltype(std::declval<std::vector<int>&>() | genex::views::transform(positive{}));
}

static_assert(par_for_eachable<std::vector<int>, noop_ref>);
static_assert(par_for_eachable<transformed, noop_val>);
static_assert(not par_for_eachable<std::list<int>, noop_ref>);
static_assert(not par_for_eachable<filtered, noop_val>);
