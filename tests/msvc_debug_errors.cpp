// MSVC's Debug runtime shows its errors in a window, such as when it finds that the stack was corrupted. GoogleTest
// only turns that off for failed assertions, so anything else would wait forever for someone to close it. This prints
// the error and ends the test instead. Only printing it isn't enough, as the test would then carry on, and could pass.
// Not "and", which MSVC doesn't know here.
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#include <cstdio>
#include <cstdlib>

namespace {
  auto __cdecl fail_on_error(const int type, char *const message, int *) -> int {
    if (type != _CRT_ERROR) { return 0; }
    std::fputs(message, stderr);
    std::fflush(stderr);
    std::_Exit(EXIT_FAILURE);
  }

  [[maybe_unused]] const auto previous_hook = _CrtSetReportHook(fail_on_error);
}
#endif
