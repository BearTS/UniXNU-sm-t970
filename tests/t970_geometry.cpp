// Both tablet sizes: exact bounds, protected ranges and first-install rules.
#include <cassert>
#include <cstdint>
#include <cstring>
static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }
static uint64_t le64(const uint8_t *p) { return le32(p) | uint64_t(le32(p + 4)) << 32; }
static uint32_t rootCrc32(const uint8_t *p, size_t n)
{
  uint32_t c = ~0u;
  while (n--) { c ^= *p++; for (int i = 0; i < 8; ++i) c = c >> 1 ^ (0xedb88320u & -(c & 1)); }
  return ~c;
}
#include "T970DataExtent.h"
#include "T970DataWindow.h"
#include "T970LargeData.h"

int main()
{
  static const uint8_t seed[32] = {7};
  const uint64_t part[2][2] = {{37292800, 62458623}, {18635520, 31218431}};
  const uint64_t end[2] = {62065402, 30825210};
  for (int i = 0; i < 2; ++i) {
    const uint64_t a = part[i][0], b = part[i][1];
    const T970Geometry *g = t970Geometry(a, b);
    assert(g && t970DataEnd(*g) == end[i] && t970DataStart(*g) == a + 5523456);
    assert(!t970Geometry(a + 1, b) && !t970Geometry(a, b + 1) && !t970Geometry(a, part[!i][1]));
    // Policy envelopes sit between the root image and Data.
    assert(kT970ImageBytes / 4096 < 5505024 && 5516624 + 6301 <= kT970DataOffset);
    assert(t970DataExtentSafe(a, b, t970DataStart(*g), end[i]) && !t970DataExtentSafe(a, b, t970DataStart(*g), end[i] + 1));
    assert(!t970DataExtentSafe(a, b, a + 5505024, a + 5505024) && !t970DataExtentSafe(a, b, a + 5522924, a + 5522924));
    // The small overlay starts right after Data and leaves the reserve alone.
    assert(t970DataFirst(1, 0, a, b, kT970ImageBytes, kT970DataBlocks, kT970ReserveBlocks) == end[i] + 1);
    assert(t970DataStart(*g) + t970LargeBlocks(*g) - 1 <= end[i]);
  }
  // 128 GB: refused until a seed is adopted, then it starts from a zeroed block only.
  const T970Geometry *real = t970Geometry(18635520, 31218431);
  uint8_t block[4096] = {};
  if (!kT970Seed128Ready) {
    assert(!t970LargeDataFirst(1, 0, 0, real->first, real->last, kT970ImageBytes, t970LargeBlocks(*real), kT970ReserveBlocks, seed));
    assert(t970LargeHeaderState(real, block, nullptr) == -1);
  }
  T970Geometry g = *real; g.seed = seed;
  assert(t970LargeHeaderState(&g, block, nullptr) == 1);
  block[4095] = 1; assert(t970LargeHeaderState(&g, block, kT970DirectHeaderHash) == -1);
  block[4095] = 0;
  memcpy(block, "SHNGDATA", 8); block[8] = 1; block[12] = 64;
  for (int i = 0; i < 8; ++i) block[16 + i] = uint8_t(g.largePages >> 8 * i);
  memcpy(block + 24, seed, 32);
  const uint32_t crc = rootCrc32(block, 60);
  for (int i = 0; i < 4; ++i) block[60 + i] = uint8_t(crc >> 8 * i);
  assert(t970LargeHeaderState(&g, block, nullptr) == 0);
  block[24] ^= 1; assert(t970LargeHeaderState(&g, block, nullptr) == -1);
  assert(t970LargeHeaderState(nullptr, block, nullptr) == -1);
}
