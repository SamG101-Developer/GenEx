#include "view_arena.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

// Each size of block, from 16 bytes up in powers of two, has a region of its own, so a block's size can be found from
// its address and needs no header. That keeps the nodes of a list as close together as malloc would put them.
namespace {
  constexpr auto region_count = 16uz;
  constexpr auto region_size = 1uz << 20;
  constexpr auto smallest_block = 16uz;
  constexpr auto page_size = 4096uz;

  struct free_block {
    free_block *next;
  };

  struct region {
    free_block *free = nullptr;
    std::size_t used = 0;
  };

  alignas(page_size) constinit std::byte storage[region_count * region_size];
  constinit auto regions = std::array<region, region_count>();
  constinit auto live_blocks = 0uz;

  // Only the thread running the benchmark uses the arena, so none of this needs to be synchronized.
  constinit thread_local auto active = false;

  constexpr auto region_for(const std::size_t size) -> std::size_t {
    return static_cast<std::size_t>(std::bit_width((size - 1) | (smallest_block - 1))) - 4;
  }

  // Blocks of a page or more are set half a page apart. Otherwise a view's input and output would sit at the same offset
  // into their pages, where the CPU can mistake a load from one for a load of what was just stored to the other.
  constexpr auto spacing_of(const std::size_t index) -> std::size_t {
    const auto block_size = smallest_block << index;
    return block_size < page_size ? block_size : block_size + page_size / 2;
  }

  // Null if the arena has no room for it.
  auto arena_allocate(const std::size_t size) -> void* {
    const auto index = region_for(size);
    if (index >= region_count) { return nullptr; }
    auto &region = regions[index];
    if (region.free != nullptr) {
      auto *const block = region.free;
      region.free = block->next;
      ++live_blocks;
      return block;
    }
    const auto spacing = spacing_of(index);
    if (region.used + spacing > region_size) { return nullptr; }
    auto *const block = storage + index * region_size + region.used;
    region.used += spacing;
    ++live_blocks;
    return block;
  }

  auto release(void *const pointer) noexcept -> void {
    // Unsigned, so anything below the storage wraps round to a large offset.
    const auto offset = reinterpret_cast<std::uintptr_t>(pointer) - reinterpret_cast<std::uintptr_t>(storage);
    if (offset >= sizeof(storage)) {
      std::free(pointer);
      return;
    }
    auto &region = regions[offset / region_size];
    region.free = ::new(pointer) free_block{region.free};
    --live_blocks;
  }
}

bench::arena_scope::arena_scope() {
  // Something that outlives its benchmark, such as a static, would be overwritten by starting again. Carrying on from
  // where the last one stopped is always safe, just less repeatable.
  if (live_blocks == 0) { regions.fill(region()); }
  active = true;
}

bench::arena_scope::~arena_scope() {
  active = false;
}

// The other unaligned forms all call one of these by default. The aligned ones never do, so they still use malloc.
auto operator new(std::size_t size) -> void* {
  if (size == 0) { size = 1; }
  if (active) {
    if (auto *const block = arena_allocate(size)) { return block; }
  }
  if (auto *const block = std::malloc(size)) { return block; }
  throw std::bad_alloc();
}

auto operator delete(void *const pointer) noexcept -> void {
  release(pointer);
}

auto operator delete(void *const pointer, std::size_t) noexcept -> void {
  release(pointer);
}
