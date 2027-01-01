module;
#include <genex/detail/macros.hpp>

export module genex.views.single;
export import genex.pipe;
import genex.views.repeat;
import std;

namespace genex::views::detail::concepts {
  template <typename T>
  concept singleable_value =
    std::copyable<T>;
}

namespace genex::views {
  struct single_fn : pipe_closure {
    template <typename T>
    requires detail::concepts::singleable_value<T>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      T value) const noexcept(
      SAFE_CALL(decltype(repeat), T, std::ptrdiff_t) and SAFE_MOVE(T)) {
      return repeat(std::move(value), std::ptrdiff_t{1});
    }
  };

  export inline constexpr single_fn single{};
}
