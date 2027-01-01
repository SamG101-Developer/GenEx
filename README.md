# GenEx

GenEx is a C++ ranges library, inspired by `range-v3` and built entirely on C++ modules. It has lazy views, in-place
actions and algorithms, all of which can be composed with pipes. Concepts restrict what each operation accepts; for
example, reversing a range requires the range to be bidirectional.

```cpp
import genex;
import std;

auto main() -> int {
  auto vec = std::vector{1, 2, 3, 4, 5};

  auto result = vec
    | genex::views::transform([](const int i) { return i * 2; })
    | genex::views::filter([](const int i) { return i % 4 == 0; })
    | genex::views::materialize
    | genex::views::reverse
    | genex::to<std::vector>();

  // result is {8, 4}
}
```

A filtered range can't be reversed, so `materialize` first collects it into a container. `to` then builds the final
vector, and it works with other containers too, such as `std::set` and `std::map`.

## Requirements

GenEx needs CMake 4.4 and a compiler with `import std`. CI builds it with GCC 16, Clang 23 and MSVC on Linux, macOS and
Windows.

Set `GENEX_BUILD_TESTS` or `GENEX_BUILD_BENCHMARKS` to build the tests or the benchmarks.

## Views

Views are lazy: they do nothing until the range is iterated over. Closures can be composed into a reusable step:

```cpp
const auto evens_doubled = genex::views::filter([](const int i) { return i % 2 == 0; })
  | genex::views::transform([](const int i) { return i * 2; });

auto result = vec | evens_doubled | genex::to<std::vector>();
```

## Actions

Actions change the range they're given, and run immediately.

```cpp
vec |= genex::actions::sort | genex::actions::unique;
```

## Algorithms

Algorithms are functions over ranges that don't return a view. They work with the views and with most containers.

```cpp
const auto any_even = genex::any_of(vec, [](const int i) { return i % 2 == 0; });
const auto total = genex::fold_left(vec, 0, std::plus{});
```

A string literal's range includes its terminator, so compare against a `std::string_view`:

```cpp
const auto greets = genex::starts_with(text, std::string_view{"hello"});
```

## Parallel

`genex::parallel` holds threaded versions of the sequential algorithms. It's a separate namespace rather than an
execution policy argument, because parallelism always has a cost and should be chosen explicitly.

```cpp
vec | genex::parallel::for_each([](auto &x) { x = expensive(x); });

// With the defaults overridden.
vec | genex::parallel::for_each(f, genex::parallel::params{.threads = 4, .threshold = 0});
```

## Iterators

`genex::iterators` provides a common way to reach a range's iterators, such as `begin` and `end`, whichever way the
container provides them.

## Hashing

`genex::hash<T>` is a fast, high-quality hash based on wyhash, the same scheme `ankerl::unordered_dense` uses. It covers
integers, enums, floats, pointers, smart pointers, strings, pairs and tuples, ranges of hashable elements, and anything
`std::hash` covers. Every output bit depends on every input bit, so it marks itself `is_avalanching`, and string hashes are
transparent.

```cpp
auto m = std::unordered_map<std::string, int, genex::hash<std::string>, std::equal_to<>>{};
m.find(std::string_view{"key"});  // No temporary string is built.
```

Strings, string views and contiguous ranges of integers hash their bytes, so `"abc"`, `std::string_view{"abc"}` and
`std::vector<char>{'a', 'b', 'c'}` all hash the same. Equal unordered containers hash the same, whatever order they hold
their elements in. Hashes can be computed at compile time, and match the runtime
result. Specialise `genex::hash` for your own types, using `genex::hash_combine` to fold together the members' hashes.

## License

GenEx is licensed under the [Boost Software License 1.0](LICENSE).
