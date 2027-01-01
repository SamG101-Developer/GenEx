module;
#include <genex/detail/macros.hpp>

export module genex.conditional.if_;
export import genex.pipe;
import genex.concepts;
import genex.meta;
import genex.operations.empty;
import std;

namespace genex::conditional::detail::concepts {
  template <typename Rng, typename Pred, typename Then>
  concept conditionally_range =
    input_range<Rng> and
    std::invocable<Pred, Rng> and
    std::invocable<Then> and
    std::convertible_to<std::invoke_result_t<Pred, Rng>, bool>;

  template <typename Rng, typename Then>
  concept conditionally_empty_range =
    input_range<Rng> and
    std::invocable<Then>;
}

namespace genex::conditional::detail::impl {
  template <typename Rng, typename Pred, typename Then>
  requires concepts::conditionally_range<Rng, Pred, Then>
  GENEX_INLINE constexpr auto do_if(
    Rng &&rng, Pred pred, Then then) -> decltype(auto) {
    if (meta::invoke(std::move(pred), std::forward<Rng>(rng))) {
      meta::invoke(std::move(then));
    }
    return std::forward<Rng>(rng);
  }

  template <typename Rng, typename Pred, typename Then>
  requires concepts::conditionally_range<Rng, Pred, Then>
  GENEX_INLINE constexpr auto do_if_not(
    Rng &&rng, Pred pred, Then then) -> decltype(auto) {
    if (not meta::invoke(std::move(pred), std::forward<Rng>(rng))) {
      meta::invoke(std::move(then));
    }
    return std::forward<Rng>(rng);
  }

  template <typename Rng, typename Then>
  requires concepts::conditionally_empty_range<Rng, Then>
  GENEX_INLINE constexpr auto do_if_empty(
    Rng &&rng, Then then) -> decltype(auto) {
    if (operations::empty(std::forward<Rng>(rng))) {
      meta::invoke(std::move(then));
    }
    return std::forward<Rng>(rng);
  }

  template <typename Rng, typename Then>
  requires concepts::conditionally_empty_range<Rng, Then>
  GENEX_INLINE constexpr auto do_if_not_empty(
    Rng &&rng, Then then) -> decltype(auto) {
    if (not operations::empty(std::forward<Rng>(rng))) {
      meta::invoke(std::move(then));
    }
    return std::forward<Rng>(rng);
  }
}

namespace genex {
  struct if_fn : pipe_closure {
    template <typename Rng, typename Pred, typename Then>
    requires conditional::detail::concepts::conditionally_range<Rng, Pred, Then>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Pred pred, Then then) const -> decltype(auto) {
      return conditional::detail::impl::do_if(
        std::forward<Rng>(rng), std::move(pred), std::move(then));
    }

    template <typename Pred, typename Then>
    requires closure_callable<Pred>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Pred pred, Then then) const noexcept(
      SAFE_CTOR(if_fn) and SAFE_MOVE(Pred) and SAFE_MOVE(Then)) -> auto {
      return meta::bind_back(
        if_fn{}, std::move(pred), std::move(then));
    }
  };

  struct if_not_fn : pipe_closure {
    template <typename Rng, typename Pred, typename Then>
    requires conditional::detail::concepts::conditionally_range<Rng, Pred, Then>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Pred pred, Then then) const -> decltype(auto) {
      return conditional::detail::impl::do_if_not(
        std::forward<Rng>(rng), std::move(pred), std::move(then));
    }

    template <typename Pred, typename Then>
    requires closure_callable<Pred>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Pred pred, Then then) const noexcept(
      SAFE_CTOR(if_not_fn) and SAFE_MOVE(Pred) and SAFE_MOVE(Then)) -> auto {
      return meta::bind_back(
        if_not_fn{}, std::move(pred), std::move(then));
    }
  };

  struct if_empty_fn : pipe_closure {
    template <typename Rng, typename Then>
    requires conditional::detail::concepts::conditionally_empty_range<Rng, Then>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Then then) const -> decltype(auto) {
      return conditional::detail::impl::do_if_empty(
        std::forward<Rng>(rng), std::move(then));
    }

    template <typename Then>
    requires closure_callable<Then>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Then then) const noexcept(
      SAFE_CTOR(if_empty_fn) and SAFE_MOVE(Then)) -> auto {
      return meta::bind_back(
        if_empty_fn{}, std::move(then));
    }
  };

  struct if_not_empty_fn : pipe_closure {
    template <typename Rng, typename Then>
    requires conditional::detail::concepts::conditionally_empty_range<Rng, Then>
    GENEX_INLINE constexpr auto operator()(
      Rng &&rng, Then then) const -> decltype(auto) {
      return conditional::detail::impl::do_if_not_empty(
        std::forward<Rng>(rng), std::move(then));
    }

    template <typename Then>
    requires closure_callable<Then>
    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      Then then) const noexcept(
      SAFE_CTOR(if_not_empty_fn) and SAFE_MOVE(Then)) -> auto {
      return meta::bind_back(
        if_not_empty_fn{}, std::move(then));
    }
  };

  export inline constexpr if_fn if_{};
  export inline constexpr if_not_fn if_not{};
  export inline constexpr if_empty_fn if_empty{};
  export inline constexpr if_not_empty_fn if_not_empty{};
}
