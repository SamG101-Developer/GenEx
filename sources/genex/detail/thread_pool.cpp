export module genex.detail.thread_pool;
import std;

namespace genex::parallel::detail {
  /// Work that's been cut into numbered shares, for whichever threads get to
  /// them first. It lives on the stack of the thread that asked for it, which
  /// doesn't leave until no worker is using it.
  struct pool_job {
    void (*run_share)(void*, std::size_t);
    void *context;
    std::size_t shares;

    // The caller always takes the first share itself.
    std::atomic<std::size_t> next_share = 1;

    // The pool's mutex guards the rest.
    std::size_t helpers_wanted;
    std::size_t helpers_inside = 0;
    std::condition_variable helpers_left;

    auto run_remaining() -> void {
      for (;;) {
        const auto share = next_share.fetch_add(1, std::memory_order_relaxed);
        if (share >= shares) { return; }
        run_share(context, share);
      }
    }
  };

  /// Threads that sleep between jobs, as starting one costs far more than waking
  /// one. The calling thread works through its own job too, so a job never needs
  /// a worker to be free. That's what stops a job started from inside another
  /// one from deadlocking.
  class thread_pool {
    std::mutex m_mutex;
    std::condition_variable m_work_ready;
    std::deque<pool_job*> m_jobs;
    std::size_t m_workers = 0;

    auto work() -> void {
      auto lock = std::unique_lock(m_mutex);
      for (;;) {
        m_work_ready.wait(lock, [this] { return not m_jobs.empty(); });
        auto &job = *m_jobs.front();
        ++job.helpers_inside;
        if (--job.helpers_wanted == 0) { m_jobs.pop_front(); }

        // Each worker wakes the next, so the caller isn't held up waking all of
        // them before it can start on its own share.
        const auto wake_another = not m_jobs.empty();
        lock.unlock();
        if (wake_another) { m_work_ready.notify_one(); }
        job.run_remaining();
        lock.lock();

        // This is notified with the lock held, as the job can be gone as soon as
        // the caller is able to see that nothing is using it.
        if (--job.helpers_inside == 0) { job.helpers_left.notify_one(); }
      }
    }

    /// If the system refuses a thread then there are just fewer to help.
    auto grow_to(const std::size_t workers) noexcept -> void {
      try {
        while (m_workers < workers) {
          std::thread([this] { work(); }).detach();
          ++m_workers;
        }
      }
      catch (...) {}
    }

  public:
    auto run(pool_job &job) -> void {
      {
        const auto lock = std::scoped_lock(m_mutex);
        grow_to(job.helpers_wanted);
        m_jobs.push_back(&job);
      }
      m_work_ready.notify_one();

      job.run_share(job.context, 0);
      job.run_remaining();

      // Every share has been taken, so nothing else should join in, but some may
      // still be running.
      auto lock = std::unique_lock(m_mutex);
      std::erase(m_jobs, &job);
      job.helpers_left.wait(lock, [&job] { return job.helpers_inside == 0; });
    }
  };

  /// Calls "run_share(context, i)" once for each "i" below "shares", on up to
  /// that many threads, and returns once they've all finished. The first share
  /// is always run by the calling thread. "run_share" can't throw.
  export auto run_on_pool(
    const std::size_t shares, void (*const run_share)(void*, std::size_t),
    void *const context) -> void {
    // This is never destroyed, and its threads never joined, so that it can
    // still be used by whatever runs while the program is exiting.
    static auto &pool = *new thread_pool();
    auto job = pool_job{
      .run_share = run_share, .context = context, .shares = shares,
      .helpers_wanted = shares - 1};
    pool.run(job);
  }
}
