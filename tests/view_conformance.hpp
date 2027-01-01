#pragma once

// Checks that a view gives the same elements whichever way it's read, whatever it's made from.
//
// A plain loop over an lvalue vector is the easiest thing for a view to get right, so these go through everything else:
// const and rvalue sources, other containers, temporary iterators, going backwards, jumping around, and copies. It's all
// "constexpr", as a compiler has to reject reading through a dangling reference there. That finds one on every platform
// without needing a sanitizer, except for sources that can only be made at runtime.
//
// Each check returns what went wrong, or nothing.

#include <gtest/gtest.h>
#include <array>
#include <concepts>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

import genex.closure;
import genex.pipe;
import genex.to_container;
import genex.views.filter;
import genex.views.reverse;

namespace conformance {
  using failure = std::string_view;

  /// What a view needs from its source. Having to say so here means that one which stops accepting something fails to
  /// compile, rather than quietly being checked less.
  struct rules {
    /// Whether it can be read only once, and end with something other than an iterator.
    bool input_source = true;
    /// The fewest elements that the source can have.
    std::size_t shortest = 0;
  };

  constexpr auto first_failure(const std::initializer_list<failure> results) -> failure {
    for (const auto result : results) {
      if (not result.empty()) { return result; }
    }
    return {};
  }

  // Elements are numbers, or strings long enough to be allocated, so that the sanitizers see a use after they're freed.
  template <typename T>
  constexpr auto make(const int i) -> T {
    if constexpr (std::same_as<T, std::string>) { return std::string(24, static_cast<char>('a' + i)); }
    else { return static_cast<T>(i); }
  }

  template <typename T>
  constexpr auto of(const std::same_as<int> auto... is) -> std::vector<T> {
    auto made = std::vector<T>();
    (made.push_back(make<T>(is)), ...);
    return made;
  }

  /// The number that an element was made from.
  constexpr auto number(const int x) -> int { return x; }
  constexpr auto number(const std::string &x) -> int { return x.front() - 'a'; }

  /// Pipes into a call, for the views whose closure can't take a string.
  template <typename F>
  struct piped : genex::pipe_closure {
    F f;

    constexpr explicit piped(F f) : f(std::move(f)) {
    }

    template <typename Rng>
    requires std::invocable<const F&, Rng>
    constexpr auto operator()(Rng &&rng) const { return f(std::forward<Rng>(rng)); }
  };

  /// An element as something to keep, with the elements of one that's a range copied out of it. This never moves, as
  /// that would change the source for whatever's checked next.
  template <typename Value, typename X>
  constexpr auto snapshot(const X &x) -> Value {
    if constexpr (std::constructible_from<Value, const X&>) { return Value(x); }
    else {
      auto made = Value();
      for (const auto &inner : x) { made.push_back(inner); }
      return made;
    }
  }

  template <typename Value, typename View>
  constexpr auto walk(View &view) -> std::vector<Value> {
    auto seen = std::vector<Value>();
    const auto last = view.end();
    for (auto it = view.begin(); it != last; ++it) { seen.push_back(snapshot<Value>(*it)); }
    return seen;
  }

  /// Every way of reading the view has to give what "exp" has.
  template <typename Value, typename View>
  constexpr auto check_reads(View &view, const std::vector<Value> &exp) -> failure {
    using I = decltype(view.begin());
    using diff_t = std::iter_difference_t<I>;
    const auto count = static_cast<diff_t>(exp.size());
    const auto matches = [&](const diff_t at, const auto &x) -> bool {
      return snapshot<Value>(x) == exp[static_cast<std::size_t>(at)];
    };

    if (walk<Value>(view) != exp) { return "a plain loop gave something else"; }
    if (walk<Value>(view) != exp) { return "a second loop gave something else"; }
    if constexpr (requires { std::as_const(view).begin(); }) {
      if (walk<Value>(std::as_const(view)) != exp) { return "a loop over the const view gave something else"; }
    }
    if constexpr (requires { view.size(); }) {
      if (static_cast<diff_t>(view.size()) != count) { return "size() is wrong"; }
    }
    if constexpr (std::sized_sentinel_for<decltype(view.end()), I>) {
      if (view.end() - view.begin() != count) { return "end() - begin() is wrong"; }
    }

    if constexpr (std::forward_iterator<I>) {
      auto it = view.begin();
      for (auto i = diff_t{0}; i < count; ++i) {
        const auto copy = it;
        if (not (copy == it)) { return "an iterator isn't equal to its copy"; }

        // Equal iterators have to refer to the same object, which they can't if it's kept in the iterator.
        if constexpr (std::is_lvalue_reference_v<std::iter_reference_t<I>>) {
          if (std::addressof(*it) != std::addressof(*copy)) { return "operator* refers to something in the iterator"; }
        }

        // The iterator that this dereferences is gone by the time it's looked at.
        auto &&stepped = *it++;
        if (not matches(i, stepped)) { return "*it++ gave something else"; }
        if (not matches(i, *copy)) { return "a copy noticed the original moving on"; }
        if (i + 1 < count and copy == it) { return "different positions are equal"; }

        auto assigned = it;
        assigned = copy;
        if (not (assigned == copy) or not matches(i, *assigned)) { return "an assigned iterator is somewhere else"; }
      }
      if (not (it == view.end())) { return "stepping through it didn't get to the end"; }
    }

    if constexpr (std::bidirectional_iterator<I>) {
      const auto before = [](I it) -> I { return --it; };
      auto it = view.begin();
      for (auto i = diff_t{0}; i < count; ++i) { ++it; }
      for (auto i = count; i > 0; --i) {
        auto &&previous = *before(it);
        if (not matches(i - 1, previous)) { return "going backwards gave something else"; }
        --it;
      }
      if (not (it == view.begin())) { return "going backwards didn't get to the start"; }
    }

    if constexpr (std::random_access_iterator<I>) {
      const auto first = view.begin();
      const auto last = first + count;
      if (not (last == view.end())) { return "begin() + size isn't the end"; }
      for (auto i = diff_t{0}; i < count; ++i) {
        auto &&indexed = first[i];
        if (not matches(i, indexed)) { return "it[n] gave something else"; }
        auto &&jumped = *(first + i);
        if (not matches(i, jumped)) { return "*(it + n) gave something else"; }
        auto &&from_end = *(last - (count - i));
        if (not matches(i, from_end)) { return "*(it - n) gave something else"; }
        if ((first + i) - first != i or first - (first + i) != -i) { return "the distance between iterators is wrong"; }
        if (not (first + i < last) or last < first + i) { return "iterators are in the wrong order"; }
      }
    }

    if constexpr (requires { view | genex::views::reverse; }) {
      auto reversed = view | genex::views::reverse;
      if (walk<Value>(reversed) != std::vector<Value>(exp.rbegin(), exp.rend())) { return "reverse gave something else"; }
    }
    return {};
  }

  /// This can move from the elements, so nothing can be checked after it. Some views are collected without being
  /// iterated over.
  template <typename Value, typename View>
  constexpr auto check_collected(View &&view, const std::vector<Value> &exp) -> failure {
    const auto collected = std::forward<View>(view) | genex::to<std::vector>();
    auto seen = std::vector<Value>();
    for (const auto &x : collected) { seen.push_back(snapshot<Value>(x)); }
    return seen == exp ? failure{} : failure{"to() gave something else"};
  }

  /// A view that isn't made from a range.
  template <typename Value, typename View>
  constexpr auto check_view(View view, const std::vector<Value> &exp) -> failure {
    const auto result = check_reads(view, exp);
    return result.empty() ? check_collected(view, exp) : result;
  }

  template <typename Value, typename Closure, typename Source>
  constexpr auto check_lvalue(
    const Closure &closure, Source source, const std::vector<Value> &exp) -> failure {
    auto view = source | closure;
    const auto result = check_reads(view, exp);
    return result.empty() ? check_collected(view, exp) : result;
  }

  template <typename Value, typename Closure, typename Source>
  constexpr auto check_rvalue(
    const Closure &closure, const Source &source, const std::vector<Value> &exp) -> failure {
    auto view = Source(source) | closure;
    if (const auto result = check_reads(view, exp); not result.empty()) { return result; }

    // What it owns can move in memory along with it.
    auto moved = std::move(view);
    if (const auto result = check_reads(moved, exp); not result.empty()) { return result; }
    return check_collected(std::move(moved), exp);
  }

  /// A view might not take every kind of container, such as a "forward_list" when it goes backwards.
  template <typename Container, typename Value, typename Closure, typename T>
  auto check_container(
    const Closure &closure, const std::vector<T> &source, const std::vector<Value> &exp) -> failure {
    if constexpr (requires(Container &c) { c | closure; }) {
      return check_lvalue(closure, Container(source.begin(), source.end()), exp);
    }
    else { return {}; }
  }

  /// Goes over a vector, but promises nothing more than that it can be read once.
  template <typename T>
  struct single_pass_source {
    struct iterator {
      using value_type = T;
      using difference_type = std::ptrdiff_t;
      using iterator_concept = std::input_iterator_tag;

      T *at = nullptr;
      T *last = nullptr;

      auto operator*() const -> T& { return *at; }
      auto operator++() -> iterator& { ++at; return *this; }
      auto operator++(int) -> void { ++at; }
      friend auto operator==(const iterator &self, std::default_sentinel_t) -> bool { return self.at == self.last; }
    };

    std::vector<T> *elems;

    auto begin() const -> iterator { return {elems->data(), elems->data() + elems->size()}; }
    auto end() const -> std::default_sentinel_t { return {}; }
  };

  template <typename Value, typename Closure, typename T>
  auto check_input_only(const Closure &closure, std::vector<T> source, const std::vector<Value> &exp) -> failure {
    return check_lvalue(closure, single_pass_source<T>{&source}, exp);
  }

  /// This can be read again, and gone backwards over, but its elements can't be counted without testing them.
  template <typename Value, typename Closure, typename T>
  auto check_filtered(const Closure &closure, std::vector<T> source, const std::vector<Value> &exp) -> failure {
    return check_lvalue(closure, source | genex::views::filter([](const auto &) { return true; }), exp);
  }

  /// Checks "source | closure", where "exp" is what it gives for all of the source. Every shorter start of the source is
  /// checked too, against a plain loop. At compile time that's only an empty one and a single element, as compilers limit
  /// how much can be evaluated.
  template <rules Rules = rules{}, typename Closure, typename T, typename Value>
  constexpr auto check_closure(
    const Closure &closure, const std::vector<T> &source, const std::vector<Value> &exp) -> failure {
    for (auto count = Rules.shortest; count <= source.size(); ++count) {
      if consteval {
        if (count > 1 and count < source.size()) { continue; }
      }
      auto part = std::vector<T>(source.begin(), source.begin() + static_cast<std::ptrdiff_t>(count));
      auto view = part | closure;
      const auto walked = walk<Value>(view);
      if (count == source.size() and walked != exp) { return "it isn't what was expected"; }

      const auto result = first_failure({
        check_lvalue(closure, part, walked),
        check_lvalue<Value, Closure, const std::vector<T>>(closure, part, walked),
        check_rvalue(closure, part, walked)});
      if (not result.empty()) { return result; }

      if not consteval {
        if constexpr (Rules.input_source) {
          if (const auto result = check_input_only(closure, part, walked); not result.empty()) { return result; }
        }
        const auto result = first_failure({
          check_filtered(closure, part, walked),
          check_container<std::list<T>>(closure, part, walked),
          check_container<std::deque<T>>(closure, part, walked),
          check_container<std::forward_list<T>>(closure, part, walked)});
        if (not result.empty()) { return result; }
      }
    }
    return {};
  }
}

// A function body that returns what one of the checks does, run at runtime.
#define CONFORMANCE_AT_RUNTIME(Name, ...)                                  \
  TEST(GenexViewConformance, Name) {                                       \
    const auto body = []() -> conformance::failure __VA_ARGS__;            \
    EXPECT_EQ(body(), conformance::failure());                             \
  }

// The same, and at compile time. If the assertion fails, comment it out to have the test say why.
#define CONFORMANCE(Name, ...)                                             \
  namespace {                                                              \
    constexpr auto conformance_##Name = []() -> conformance::failure __VA_ARGS__; \
  }                                                                        \
  static_assert(conformance_##Name().empty());                             \
  TEST(GenexViewConformance, Name) {                                       \
    EXPECT_EQ(conformance_##Name(), conformance::failure());               \
  }

// With numbers and then strings as "T", at runtime.
#define CONFORMANCE_OF_EACH_AT_RUNTIME(Name, ...)                          \
  namespace {                                                              \
    template <typename T>                                                  \
    auto conformance_##Name() -> conformance::failure __VA_ARGS__          \
  }                                                                        \
  TEST(GenexViewConformance, Name) {                                       \
    EXPECT_EQ(conformance_##Name<int>(), conformance::failure());          \
    EXPECT_EQ(conformance_##Name<std::string>(), conformance::failure());  \
  }

// The same, and at compile time.
#define CONFORMANCE_OF_EACH(Name, ...)                                     \
  namespace {                                                              \
    template <typename T>                                                  \
    constexpr auto conformance_##Name() -> conformance::failure __VA_ARGS__ \
  }                                                                        \
  static_assert(conformance_##Name<int>().empty());                        \
  static_assert(conformance_##Name<std::string>().empty());                \
  TEST(GenexViewConformance, Name) {                                       \
    EXPECT_EQ(conformance_##Name<int>(), conformance::failure());          \
    EXPECT_EQ(conformance_##Name<std::string>(), conformance::failure());  \
  }
