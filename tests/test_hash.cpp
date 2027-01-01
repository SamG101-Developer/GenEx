#include <gtest/gtest.h>

import genex.hash;
import std;

namespace {
  enum class colour : std::uint8_t { red, green, blue };

  struct no_hash {
    int x;
  };

  struct std_hashed {
    int x;
    auto operator==(const std_hashed&) const -> bool = default;
  };

  struct std_avalanching_hashed {
    int x;
  };
}

template <>
struct std::hash<std_hashed> {
  auto operator()(const std_hashed &v) const noexcept -> std::size_t {
    return static_cast<std::size_t>(v.x);
  }
};

template <>
struct std::hash<std_avalanching_hashed> {
  using is_avalanching = void;

  auto operator()(const std_avalanching_hashed &v) const noexcept -> std::size_t {
    return static_cast<std::size_t>(v.x) + 1000;
  }
};

namespace {
  template <typename T>
  auto h(const T &x) -> std::uint64_t {
    return genex::hash<T>{}(x);
  }
}

TEST(GenexHash, IsAvalanching) {
  EXPECT_TRUE((requires { typename genex::hash<int>::is_avalanching; }));
  EXPECT_TRUE((requires { typename genex::hash<std::string>::is_avalanching; }));
  EXPECT_TRUE((requires { typename genex::hash<std::vector<int>>::is_avalanching; }));
  EXPECT_TRUE((requires { typename genex::hash<std_hashed>::is_avalanching; }));
}

TEST(GenexHash, NotHashable) {
  EXPECT_FALSE((std::is_default_constructible_v<genex::hash<no_hash>>));
  EXPECT_FALSE((std::invocable<genex::hash<no_hash>, const no_hash&>));
  EXPECT_FALSE((std::invocable<genex::hash<std::vector<no_hash>>, const std::vector<no_hash>&>));
  EXPECT_FALSE((std::invocable<genex::hash<std::pair<int, no_hash>>, const std::pair<int, no_hash>&>));
}

TEST(GenexHash, Noexcept) {
  EXPECT_TRUE((std::is_nothrow_invocable_v<genex::hash<int>, int>));
  EXPECT_TRUE((std::is_nothrow_invocable_v<genex::hash<std::string>, const std::string&>));
  EXPECT_TRUE((std::is_nothrow_invocable_v<genex::hash<std::pair<int, std::string>>, const std::pair<int, std::string>&>));
  EXPECT_TRUE((std::is_nothrow_invocable_v<genex::hash<std_hashed>, const std_hashed&>));
}

TEST(GenexHash, IntegersDiffer) {
  auto seen = std::unordered_set<std::uint64_t>{};
  for (auto i = 0; i < 10000; ++i) { seen.insert(h(i)); }
  EXPECT_EQ(seen.size(), 10000uz);
}

TEST(GenexHash, LowBitsAreSpread) {
  // Consecutive integers have to land in every bucket of a power of two table,
  // which an identity hash would only do by luck of the keys.
  constexpr auto buckets = 1024uz;
  auto counts = std::vector<int>(buckets);
  for (auto i = 0uz; i < buckets * 16; ++i) { ++counts[h(i * buckets) & (buckets - 1)]; }
  for (const auto c : counts) { EXPECT_GT(c, 0); }
}

TEST(GenexHash, IntegerTypesAgree) {
  EXPECT_EQ(h(5), h(5u));
  EXPECT_EQ(h(5), h(5ll));
  EXPECT_EQ(h(colour::blue), h(std::uint8_t{2}));
}

TEST(GenexHash, CvIgnored) {
  EXPECT_EQ(genex::hash<const int>{}(7), genex::hash<int>{}(7));
}

TEST(GenexHash, Floating) {
  EXPECT_EQ(h(0.0), h(-0.0));
  EXPECT_EQ(h(0.0f), h(-0.0f));
  EXPECT_NE(h(1.0), h(2.0));
  EXPECT_NE(h(1.0), h(-1.0));
}

TEST(GenexHash, StringsAndViewsAgree) {
  const auto s = std::string{"hello world"};
  const auto v = std::string_view{s};
  EXPECT_EQ(h(s), h(v));
  EXPECT_EQ(genex::hash<std::string>{}("hello world"), h(s));
  EXPECT_EQ(genex::hash<std::string>{}(v), h(s));
  EXPECT_EQ(genex::hash_bytes(s.data(), s.size()), h(s));
  EXPECT_EQ(h(std::vector<char>(s.begin(), s.end())), h(s));
}

TEST(GenexHash, StringIsTransparent) {
  auto m = std::unordered_map<std::string, int, genex::hash<std::string>, std::equal_to<>>{};
  m["apple"] = 1;
  m["pear"] = 2;
  EXPECT_EQ(m.find(std::string_view{"pear"})->second, 2);
  EXPECT_EQ(m.find("apple")->second, 1);
  EXPECT_EQ(m.find("plum"), m.end());
}

TEST(GenexHash, EveryLengthDiffers) {
  // Covers each path through the byte hash: empty, 1-3, 4-16, 17-48 and longer.
  auto seen = std::unordered_set<std::uint64_t>{};
  for (auto n = 0uz; n <= 200; ++n) { seen.insert(h(std::string(n, 'a'))); }
  EXPECT_EQ(seen.size(), 201uz);
}

TEST(GenexHash, EveryByteMatters) {
  for (const auto n : {1uz, 3uz, 4uz, 7uz, 8uz, 16uz, 17uz, 48uz, 49uz, 100uz}) {
    const auto base = std::string(n, 'x');
    const auto original = h(base);
    for (auto i = 0uz; i < n; ++i) {
      auto changed = base;
      changed[i] = 'y';
      EXPECT_NE(h(changed), original) << "length " << n << ", byte " << i;
    }
  }
}

TEST(GenexHash, WideStrings) {
  EXPECT_NE(h(std::u32string{U"ab"}), h(std::u32string{U"ba"}));
  EXPECT_EQ(h(std::u16string{u"abc"}), h(std::u16string_view{u"abc"}));
}

TEST(GenexHash, ConstexprMatchesRuntime) {
  constexpr auto s = genex::hash<std::string_view>{}("the quick brown fox jumps over the lazy dog, twice over");
  auto runtime = std::string{"the quick brown fox jumps over the lazy dog, twice over"};
  EXPECT_EQ(s, h(runtime));

  constexpr auto short_s = genex::hash<std::string_view>{}("ab");
  EXPECT_EQ(short_s, h(std::string{"ab"}));

  constexpr auto i = genex::hash<int>{}(42);
  EXPECT_EQ(i, h(42));

  // Elements wider than a byte are split into their bytes at compile time.
  constexpr auto v = [] {
    const auto vec = std::vector<std::uint32_t>{1, 0xdeadbeef, 3, 4, 5, 6, 7};
    return genex::hash<std::vector<std::uint32_t>>{}(vec);
  }();
  EXPECT_EQ(v, h(std::vector<std::uint32_t>{1, 0xdeadbeef, 3, 4, 5, 6, 7}));

  constexpr auto t = genex::hash<std::tuple<int, colour, std::string_view>>{}({1, colour::red, "x"});
  EXPECT_EQ(t, h(std::tuple<int, colour, std::string_view>{1, colour::red, "x"}));
}

TEST(GenexHash, TuplesAndPairs) {
  EXPECT_NE(h(std::pair{1, 2}), h(std::pair{2, 1}));
  EXPECT_EQ(h(std::pair{1, 2}), h(std::tuple{1, 2}));
  EXPECT_NE(h(std::tuple{1, 2, 3}), h(std::tuple{1, 2}));
  EXPECT_NE(h(std::pair{std::string{"a"}, 1}), h(std::pair{std::string{"b"}, 1}));
}

TEST(GenexHash, Ranges) {
  EXPECT_EQ(h(std::vector{1, 2, 3}), h(std::array{1, 2, 3}));
  EXPECT_NE(h(std::vector{1, 2, 3}), h(std::vector{3, 2, 1}));
  EXPECT_NE(h(std::vector<int>{}), h(std::vector{0}));
  EXPECT_NE(h(std::list{1, 2}), h(std::list{2, 1}));
  EXPECT_NE(h(std::list<int>{}), h(std::list{0}));
  EXPECT_NE(h(std::vector<std::string>{"ab", "c"}), h(std::vector<std::string>{"a", "bc"}));
  EXPECT_NE(h(std::vector<double>{1.0}), h(std::vector<double>{2.0}));
}

TEST(GenexHash, Pointers) {
  auto a = 1;
  auto b = 2;
  EXPECT_NE(h(&a), h(&b));
  EXPECT_EQ(h(&a), genex::hash<const int*>{}(&a));

  auto u = std::make_unique<int>(3);
  EXPECT_EQ(h(u), h(u.get()));
  auto s = std::make_shared<int>(4);
  EXPECT_EQ(h(s), h(s.get()));
}

TEST(GenexHash, FallsBackToStdHash) {
  // An identity std::hash is mixed, but one that says it avalanches isn't.
  EXPECT_NE(h(std_hashed{5}), 5u);
  EXPECT_NE(h(std_hashed{5}), h(std_hashed{6}));
  EXPECT_EQ(h(std_avalanching_hashed{5}), 1005u);
  EXPECT_NE(h(std::optional<int>{1}), h(std::optional<int>{2}));
}

TEST(GenexHash, Combine) {
  const auto a = h(1);
  const auto b = h(2);
  EXPECT_NE(genex::hash_combine(a, b), genex::hash_combine(b, a));
  EXPECT_NE(genex::hash_combine(0, a), a);
}

TEST(GenexHash, UsableInUnorderedMap) {
  auto m = std::unordered_map<std::pair<int, int>, int, genex::hash<std::pair<int, int>>>{};
  for (auto i = 0; i < 100; ++i) { m[{i, -i}] = i; }
  EXPECT_EQ(m.size(), 100uz);
  EXPECT_EQ((m[{42, -42}]), 42);
}

// Equal unordered containers can hold their elements in different orders.
TEST(GenexHash, UnorderedContainers) {
  auto a = std::unordered_set<int>{};
  auto b = std::unordered_set<int>{};
  b.reserve(1000);
  for (auto i = 0; i < 20; ++i) { a.insert(i); }
  for (auto i = 19; i >= 0; --i) { b.insert(i); }
  ASSERT_EQ(a, b);
  ASSERT_FALSE(std::equal(a.begin(), a.end(), b.begin()));
  EXPECT_EQ(h(a), h(b));

  auto m = std::unordered_map<std::string, int>{};
  auto n = std::unordered_map<std::string, int>{};
  n.reserve(1000);
  for (auto i = 0; i < 20; ++i) { m.emplace(std::to_string(i), i); }
  for (auto i = 19; i >= 0; --i) { n.emplace(std::to_string(i), i); }
  ASSERT_EQ(m, n);
  EXPECT_EQ(h(m), h(n));
}

TEST(GenexHash, UnorderedContainersThatDiffer) {
  using set = std::unordered_set<int>;
  using multiset = std::unordered_multiset<int>;
  EXPECT_NE(h(set{1, 4}), h(set{2, 3}));
  EXPECT_NE(h(set{}), h(set{0}));
  EXPECT_NE(h(multiset{1}), h(multiset{1, 1}));
  EXPECT_NE(h(multiset{1, 1}), h(multiset{2, 2}));
}
