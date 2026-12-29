// A sample of what spp uses, all through "import genex": views, actions, algorithms and the thread pool. Each check has
// its own exit code.
import genex;
import std;

auto main() -> int {
  auto vec = std::vector{5, 3, 1, 4, 2, 6};
  vec |= genex::actions::sort;
  vec |= genex::actions::remove_if([](const int x) { return x > 5; });
  if (vec != std::vector{1, 2, 3, 4, 5}) { return 1; }

  const auto doubled = vec
    | genex::views::filter([](const int x) { return x % 2 == 1; })
    | genex::views::transform([](const int x) { return x * 2; })
    | genex::to<std::vector>();
  if (doubled != std::vector{2, 6, 10}) { return 2; }

  if (not genex::any_of(vec, [](const int x) { return x == 4; })) { return 3; }
  if (genex::contains(vec, 6)) { return 4; }
  if (genex::fold_left(vec, 0, std::plus{}) != 15) { return 5; }

  auto ptrs = std::vector<std::unique_ptr<int>>{};
  ptrs.emplace_back(std::make_unique<int>(7));
  const auto raw = ptrs | genex::views::ptr | genex::to<std::vector>();
  if (raw.size() != 1 or *raw[0] != 7) { return 6; }

  vec | genex::parallel::for_each(
    [](int &x) { x += 1; }, genex::parallel::params{.threads = 2, .threshold = 0});
  if (vec != std::vector{2, 3, 4, 5, 6}) { return 7; }
  return 0;
}
