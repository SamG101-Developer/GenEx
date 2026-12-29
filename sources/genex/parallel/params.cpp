export module genex.parallel.params;
import std;

namespace genex::parallel {
  /// Tuning knobs shared by every parallel algorithm. The defaults are
  /// deliberately conservative: parallelism is only ever a win when the
  /// per-element work is expensive enough to pay for waking other threads, so
  /// small ranges silently run on the calling thread. The threads are kept
  /// between calls, and shared by every algorithm.
  ///
  ///  - "threads" is the most threads to use, including the calling thread,
  ///    which always takes the first chunk. Fewer are used if the others are
  ///    busy, or if the work is done before they wake, so chunks shouldn't wait
  ///    for each other. "0" means "ask the hardware"; "1" forces the serial
  ///    path.
  ///    Each thread takes several chunks, so that one slow stretch of a range
  ///    doesn't leave the rest with nothing to do.
  ///  - "threshold" is the element count below which the range is not split at
  ///    all. Set it to "0" to always split (useful in benchmarks, and when the
  ///    callable is known to be very expensive).
  export struct params {
    std::size_t threads = 0;
    std::size_t threshold = 1uz << 14;
  };
}
