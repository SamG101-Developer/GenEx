module;
#include <genex/detail/macros.hpp>
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_X64)
#include <intrin.h>
#endif

export module genex.hash;
import genex.concepts;
import genex.iterators.access;
import std;

/// The wyhash family of hashes (https://github.com/wangyi-fudan/wyhash), as
/// ankerl::unordered_dense uses it. Everything reduces to "mum": a 64x64 to
/// 128-bit multiply, with the two halves folded together. That makes each
/// output bit depend on every input bit, at the cost of one multiply.
namespace genex::detail::wyhash {
  inline constexpr std::uint64_t secret[4] = {
    0xa0761d6478bd642full, 0xe7037ed1a0b428dbull,
    0x8ebc6af09c88c6e3ull, 0x589965cc75374cc3ull};

  /// What a single integer is mixed with: the 64-bit golden ratio.
  inline constexpr std::uint64_t golden = 0x9e3779b97f4a7c15ull;

  /// What each element of a sequence is folded in with.
  inline constexpr std::uint64_t fold_key = 0x9ddfea08eb382d69ull;

  GENEX_INLINE constexpr auto portable_mum(
    std::uint64_t &a, std::uint64_t &b) noexcept -> void {
    constexpr auto mask = std::uint64_t{0xffffffff};
    const auto ll = (a & mask) * (b & mask);
    const auto hl = (a >> 32) * (b & mask);
    const auto lh = (a & mask) * (b >> 32);
    const auto hh = (a >> 32) * (b >> 32);
    const auto cross = (ll >> 32) + (hl & mask) + lh;
    b = (hl >> 32) + (cross >> 32) + hh;
    a = (cross << 32) | (ll & mask);
  }

  /// Replaces "a" and "b" with the low and high halves of their product.
  GENEX_INLINE constexpr auto mum(
    std::uint64_t &a, std::uint64_t &b) noexcept -> void {
#if defined(__SIZEOF_INT128__)
    __extension__ typedef unsigned __int128 u128;
    const auto r = static_cast<u128>(a) * b;
    a = static_cast<std::uint64_t>(r);
    b = static_cast<std::uint64_t>(r >> 64);
#elif defined(_MSC_VER) && !defined(__clang__) && defined(_M_X64)
    if consteval { portable_mum(a, b); }
    else { a = _umul128(a, b, &b); }
#else
    portable_mum(a, b);
#endif
  }

  [[nodiscard]] GENEX_INLINE constexpr auto mix(
    std::uint64_t a, std::uint64_t b) noexcept -> std::uint64_t {
    mum(a, b);
    return a ^ b;
  }

  /// The types whose objects can be read as bytes during constant evaluation,
  /// by splitting their values. That needs them to have no padding, so that
  /// their bytes are exactly their value.
  template <typename T>
  concept splittable =
    (std::integral<T> or std::is_enum_v<T>) and
    std::has_unique_object_representations_v<T>;

  template <splittable T>
  [[nodiscard]] GENEX_INLINE constexpr auto as_unsigned(const T x) noexcept {
    if constexpr (std::is_enum_v<T>) { return as_unsigned(std::to_underlying(x)); }
    else if constexpr (std::same_as<T, bool>) { return static_cast<unsigned char>(x); }
    else { return static_cast<std::make_unsigned_t<T>>(x); }
  }

  /// Reads "N" bytes from "i" bytes past "p", as a little-endian number. At
  /// runtime this is a plain unaligned load. At compile time it splits each
  /// element into the bytes it would have in memory, so that both give the
  /// same hash.
  template <std::size_t N, splittable T>
  [[nodiscard]] GENEX_INLINE constexpr auto read(
    const T *p, const std::size_t i) noexcept -> std::uint64_t {
    if consteval {
      auto r = std::uint64_t{};
      for (auto k = 0uz; k < N; ++k) {
        const auto at = i + k;
        const auto byte = std::endian::native == std::endian::little
          ? at % sizeof(T)
          : sizeof(T) - 1 - at % sizeof(T);
        const auto value = static_cast<std::uint64_t>(as_unsigned(p[at / sizeof(T)]));
        r |= ((value >> (8 * byte)) & 0xff) << (8 * k);
      }
      return r;
    }
    else {
      using word = std::conditional_t<N == 8, std::uint64_t,
        std::conditional_t<N == 4, std::uint32_t, std::uint8_t>>;
      auto r = word{};
      std::memcpy(&r, reinterpret_cast<const unsigned char*>(p) + i, N);
      if constexpr (std::endian::native == std::endian::big) { r = std::byteswap(r); }
      return r;
    }
  }

  /// Reads 1 to 3 bytes, by reading the first, middle and last. These overlap
  /// for fewer than 3, which is fine as the length is mixed in separately.
  template <splittable T>
  [[nodiscard]] GENEX_INLINE constexpr auto read_small(
    const T *p, const std::size_t k) noexcept -> std::uint64_t {
    return (read<1>(p, 0) << 16) | (read<1>(p, k >> 1) << 8) | read<1>(p, k - 1);
  }

  /// Hashes the "len" bytes that "p" points to.
  template <splittable T>
  [[nodiscard]] constexpr auto hash_bytes(
    const T *p, const std::size_t len) noexcept -> std::uint64_t {
    auto seed = secret[0];
    auto a = std::uint64_t{};
    auto b = std::uint64_t{};

    if (len <= 16) [[likely]] {
      if (len >= 4) [[likely]] {
        const auto step = (len >> 3) << 2;
        a = (read<4>(p, 0) << 32) | read<4>(p, step);
        b = (read<4>(p, len - 4) << 32) | read<4>(p, len - 4 - step);
      }
      else if (len > 0) [[likely]] {
        a = read_small(p, len);
      }
    }
    else {
      auto i = len;
      auto at = 0uz;
      if (i > 48) [[unlikely]] {
        auto see1 = seed;
        auto see2 = seed;
        do {
          seed = mix(read<8>(p, at) ^ secret[1], read<8>(p, at + 8) ^ seed);
          see1 = mix(read<8>(p, at + 16) ^ secret[2], read<8>(p, at + 24) ^ see1);
          see2 = mix(read<8>(p, at + 32) ^ secret[3], read<8>(p, at + 40) ^ see2);
          at += 48;
          i -= 48;
        } while (i > 48);
        seed ^= see1 ^ see2;
      }
      while (i > 16) [[unlikely]] {
        seed = mix(read<8>(p, at) ^ secret[1], read<8>(p, at + 8) ^ seed);
        at += 16;
        i -= 16;
      }
      a = read<8>(p, at + i - 16);
      b = read<8>(p, at + i - 8);
    }

    return mix(secret[1] ^ len, mix(a ^ secret[1], b ^ seed));
  }

  /// Hashes a single integer.
  [[nodiscard]] GENEX_INLINE constexpr auto hash_int(
    const std::uint64_t x) noexcept -> std::uint64_t {
    return mix(x, golden);
  }

  /// Folds the next hash of a sequence into the state. Rotating the state makes
  /// the order matter, and the offset stops leading zeros from vanishing.
  [[nodiscard]] GENEX_INLINE constexpr auto fold(
    const std::uint64_t state, const std::uint64_t value) noexcept -> std::uint64_t {
    return mix(std::rotl(state, 23) + value + secret[0], fold_key);
  }
}

namespace genex {
  export template <typename T>
  struct hash;
}

namespace genex::detail {
  template <typename T>
  struct is_basic_string : std::false_type {
  };

  template <typename C, typename Tr, typename A>
  struct is_basic_string<std::basic_string<C, Tr, A>> : std::true_type {
  };

  template <typename C, typename Tr>
  struct is_basic_string<std::basic_string_view<C, Tr>> : std::true_type {
  };

  template <typename T>
  concept string_like =
    is_basic_string<T>::value and
    char_like<typename T::value_type>;

  template <typename T>
  concept std_hashable =
    std::is_default_constructible_v<std::hash<T>> and
    requires(const T &t) {
      { std::hash<T>{}(t) } -> std::convertible_to<std::size_t>;
    };

  template <typename T>
  concept std_avalanching = requires { typename std::hash<T>::is_avalanching; };

  template <typename T>
  concept hashable = std::invocable<const genex::hash<T>&, const T&>;

  template <typename T>
  concept byte_hashable_range =
    contiguous_range<const T> and
    sized_range<const T> and
    wyhash::splittable<range_value_t<const T>> and
    std::same_as<
      std::remove_cvref_t<range_reference_t<const T>>,
      range_value_t<const T>>;

  /// Equal unordered containers can hold their elements in different orders.
  template <typename T>
  concept unordered_range =
    input_range<const T> and
    requires { typename T::hasher; typename T::key_equal; };

  enum class hash_kind {
    string, integral, enumeration, floating, pointer, smart_pointer, tuple,
    standard, unordered, range, none
  };

  template <typename T>
  [[nodiscard]] consteval auto select_hash_kind() -> hash_kind {
    if constexpr (string_like<T>) { return hash_kind::string; }
    else if constexpr (std::integral<T>) { return hash_kind::integral; }
    else if constexpr (std::is_enum_v<T>) { return hash_kind::enumeration; }
    else if constexpr (std::same_as<T, float> or std::same_as<T, double>) {
      return hash_kind::floating;
    }
    else if constexpr (std::is_pointer_v<T>) { return hash_kind::pointer; }
    else if constexpr (unique_ptr_like<T> or shared_ptr_like<T>) {
      return hashable<std::remove_cvref_t<decltype(std::declval<const T&>().get())>>
        ? hash_kind::smart_pointer
        : hash_kind::none;
    }
    else if constexpr (tuple_like<T> or pair_like<T>) {
      return []<std::size_t... I>(std::index_sequence<I...>) {
        return (hashable<std::tuple_element_t<I, T>> and ...)
          ? hash_kind::tuple
          : hash_kind::none;
      }(std::make_index_sequence<std::tuple_size_v<T>>{});
    }
    else if constexpr (std_hashable<T>) { return hash_kind::standard; }
    else if constexpr (input_range<const T>) {
      if (not hashable<range_value_t<const T>>) { return hash_kind::none; }
      return unordered_range<T> ? hash_kind::unordered : hash_kind::range;
    }
    else { return hash_kind::none; }
  }

  template <typename T, hash_kind = select_hash_kind<T>()>
  struct hash_impl {
    hash_impl() = delete;
    hash_impl(const hash_impl&) = delete;
    auto operator=(const hash_impl&) -> hash_impl& = delete;
  };

  /// Strings hash their characters' bytes, so a string, a string view and a
  /// vector of the same characters all hash the same. Lookup is transparent:
  /// anything that converts to the string view can be hashed without
  /// building a string.
  template <typename T>
  struct hash_impl<T, hash_kind::string> {
    using is_avalanching = void;
    using is_transparent = void;
    using view_type = std::basic_string_view<typename T::value_type, typename T::traits_type>;

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const view_type s) const noexcept -> std::uint64_t {
      return wyhash::hash_bytes(s.data(), s.size() * sizeof(typename T::value_type));
    }
  };

  template <typename T>
  struct hash_impl<T, hash_kind::integral> {
    using is_avalanching = void;

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const T x) const noexcept -> std::uint64_t {
      return wyhash::hash_int(static_cast<std::uint64_t>(x));
    }
  };

  template <typename T>
  struct hash_impl<T, hash_kind::enumeration> {
    using is_avalanching = void;

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const T x) const noexcept -> std::uint64_t {
      return wyhash::hash_int(static_cast<std::uint64_t>(std::to_underlying(x)));
    }
  };

  /// Zero and negative zero compare equal, so they have to hash the same.
  template <typename T>
  struct hash_impl<T, hash_kind::floating> {
    using is_avalanching = void;

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const T x) const noexcept -> std::uint64_t {
      using bits = std::conditional_t<sizeof(T) == 8, std::uint64_t, std::uint32_t>;
      return x == T{0}
        ? wyhash::hash_int(0)
        : wyhash::hash_int(std::bit_cast<bits>(x));
    }
  };

  template <typename T>
  struct hash_impl<T, hash_kind::pointer> {
    using is_avalanching = void;

    [[nodiscard]] GENEX_INLINE auto operator()(
      const T p) const noexcept -> std::uint64_t {
      return wyhash::hash_int(reinterpret_cast<std::uintptr_t>(p));
    }
  };

  /// A smart pointer hashes the same as the pointer it holds.
  template <typename T>
  struct hash_impl<T, hash_kind::smart_pointer> {
    using is_avalanching = void;
    using pointer = std::remove_cvref_t<decltype(std::declval<const T&>().get())>;

    [[nodiscard]] GENEX_INLINE auto operator()(
      const T &p) const noexcept(
      SAFE_CALL(const genex::hash<pointer>&, pointer)) -> std::uint64_t {
      return genex::hash<pointer>{}(p.get());
    }
  };

  /// Integers and enums go in as they are, as folding mixes them anyway.
  template <typename T>
  [[nodiscard]] GENEX_INLINE constexpr auto element_hash(const T &x) noexcept(
    std::integral<T> or std::is_enum_v<T> or
    SAFE_CALL(const genex::hash<T>&, const T&)) -> std::uint64_t {
    if constexpr (std::integral<T>) { return static_cast<std::uint64_t>(x); }
    else if constexpr (std::is_enum_v<T>) { return static_cast<std::uint64_t>(std::to_underlying(x)); }
    else { return genex::hash<T>{}(x); }
  }

  template <typename T>
  struct hash_impl<T, hash_kind::tuple> {
    using is_avalanching = void;

    template <std::size_t... I>
    static constexpr auto nothrow(std::index_sequence<I...>) -> bool {
      return (noexcept(element_hash(std::declval<const std::tuple_element_t<I, T>&>())) and ...);
    }

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const T &t) const noexcept(
      nothrow(std::make_index_sequence<std::tuple_size_v<T>>{})) -> std::uint64_t {
      return [&]<std::size_t... I>(std::index_sequence<I...>) {
        auto h = std::uint64_t{};
        ((h = wyhash::fold(h, element_hash(std::get<I>(t)))), ...);
        return h;
      }(std::make_index_sequence<std::tuple_size_v<T>>{});
    }
  };

  /// Anything else that "std::hash" covers is passed through it, and mixed
  /// unless it says it already avalanches. Most standard library hashes of
  /// integers are the identity, which would fill hash tables unevenly.
  template <typename T>
  struct hash_impl<T, hash_kind::standard> {
    using is_avalanching = void;

    [[nodiscard]] GENEX_INLINE constexpr auto operator()(
      const T &x) const noexcept(
      SAFE_CALL(std::hash<T>, const T&)) -> std::uint64_t {
      const auto h = static_cast<std::uint64_t>(std::hash<T>{}(x));
      if constexpr (std_avalanching<T>) { return h; }
      else { return wyhash::hash_int(h); }
    }
  };

  /// Adding up the elements' hashes gives the same result in any order. Each is
  /// mixed first, as otherwise {1, 4} would hash the same as {2, 3}.
  template <typename T>
  struct hash_impl<T, hash_kind::unordered> {
    using is_avalanching = void;

    [[nodiscard]] constexpr auto operator()(
      const T &rng) const -> std::uint64_t {
      using value = range_value_t<const T>;
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);

      auto h = std::uint64_t{};
      auto n = std::uint64_t{};
      for (; first != last; ++first, ++n) {
        h += wyhash::fold(0, element_hash<value>(*first));
      }
      return wyhash::mix(h ^ wyhash::secret[1], n ^ wyhash::secret[0]);
    }
  };

  /// A contiguous range of integers or enums hashes its bytes, which is much
  /// faster than hashing each element. Any other range folds in its elements'
  /// hashes, so equal ranges of different kinds may hash differently.
  template <typename T>
  struct hash_impl<T, hash_kind::range> {
    using is_avalanching = void;

    [[nodiscard]] constexpr auto operator()(
      const T &rng) const -> std::uint64_t {
      using value = range_value_t<const T>;
      auto first = iterators::begin(rng);
      auto last = iterators::end(rng);

      if constexpr (byte_hashable_range<T>) {
        const auto size = static_cast<std::size_t>(last - first);
        return size == 0
          ? wyhash::hash_bytes(static_cast<const value*>(nullptr), 0)
          : wyhash::hash_bytes(std::to_address(first), size * sizeof(value));
      }
      else {
        auto h = std::uint64_t{};
        auto n = std::uint64_t{};
        for (; first != last; ++first, ++n) {
          h = wyhash::fold(h, element_hash<value>(*first));
        }
        return wyhash::mix(h, n ^ wyhash::secret[0]);
      }
    }
  };
}

namespace genex {
  /// A fast, high-quality hash, for use with any hash table. Every output bit
  /// depends on every input bit, so the result can be reduced to a table index
  /// by taking its low bits, and "is_avalanching" says so to tables that check
  /// for it, such as "ankerl::unordered_dense".
  ///
  /// It covers integers, enums, floats, pointers, smart pointers, strings and
  /// string views, pairs and tuples, ranges of hashable elements, and anything
  /// "std::hash" covers. Specialise it to cover other types.
  ///
  /// The results aren't stable between versions or platforms, and aren't
  /// suitable for anything that needs to resist attacks.
  export template <typename T>
  struct hash : detail::hash_impl<std::remove_cv_t<T>> {
  };

  /// Hashes "size" bytes from "data", as "genex::hash" does for a string.
  export [[nodiscard]] inline auto hash_bytes(
    const void *data, const std::size_t size) noexcept -> std::uint64_t {
    return detail::wyhash::hash_bytes(static_cast<const unsigned char*>(data), size);
  }

  /// Combines two hashes, which is what a specialisation for a type with many
  /// members needs. The order matters, as the hash of a sequence should.
  export [[nodiscard]] GENEX_INLINE constexpr auto hash_combine(
    const std::uint64_t seed, const std::uint64_t h) noexcept -> std::uint64_t {
    return detail::wyhash::fold(seed, h);
  }
}
