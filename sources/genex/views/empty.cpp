module;
#include <genex/detail/macros.hpp>

export module genex.views.empty;
export import genex.pipe;
import genex.concepts;
import std;

namespace genex::views::detail::concepts {
  template <typename T>
  concept emptyable_value =
    std::is_object_v<T>;
}

namespace genex::views::detail::impl {
  template <typename T>
  requires concepts::emptyable_value<T>
  struct empty_view : view_base {
    [[nodiscard]] GENEX_INLINE constexpr auto begin() const noexcept
      -> const T* {
      return nullptr;
    }

    [[nodiscard]] GENEX_INLINE constexpr auto end() const noexcept
      -> const T* {
      return nullptr;
    }

    [[nodiscard]] GENEX_INLINE constexpr auto size() const noexcept
      -> std::size_t {
      return 0uz;
    }

    [[nodiscard]] GENEX_INLINE constexpr auto empty() const noexcept
      -> bool {
      return true;
    }
  };
}

namespace genex::views {
  export template <typename T>
  requires detail::concepts::emptyable_value<T>
  inline constexpr detail::impl::empty_view<T> empty{};
}
