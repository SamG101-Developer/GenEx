#pragma once

namespace bench {
  // While one of these is alive, everything this thread allocates with new comes from an arena that starts out the same
  // each time. Create it before a benchmark's data, so that the data is destroyed first.
  //
  // Views are collected into a new container on every iteration, so their benchmarks can't reuse one buffer like the
  // actions do. With malloc, what that costs and where the container ends up depend on what else is on the heap, and so on
  // which other benchmarks were registered or ran first. Here, allocating is always a few instructions, and both sides of
  // a pair start from the same layout.
  class arena_scope {
  public:
    arena_scope();
    ~arena_scope();

    arena_scope(const arena_scope &) = delete;
    auto operator=(const arena_scope &) -> arena_scope& = delete;
  };
}
