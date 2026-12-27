// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>
#include "T970Seed128.h"

// Offsets inside the unixnu partition, in 4 KiB blocks. They are the same on every SM-T970.
constexpr uint64_t kT970ImageBytes = 9382658048ULL;
constexpr uint64_t kT970DataOffset = 5523456ULL;
constexpr uint64_t kT970OverlayBlocks = 131077ULL;
constexpr uint64_t kT970ReserveBlocks = 262144ULL;

static const uint8_t kT970LargeSeed[32] = {
  0xd4,0x37,0x2c,0x71,0xbe,0x21,0x6b,0xed,0x6f,0x82,0x78,0x02,0x6f,0xb6,0xbd,0x08,
  0xd5,0x2f,0xa7,0x56,0x5f,0xed,0x02,0x76,0xa9,0xbe,0x8f,0xff,0xac,0x8b,0x2c,0xb9
};
static const uint8_t kT970DirectHeaderHash[32] = {
  0xf1,0xd8,0x80,0xae,0x3b,0xb4,0xad,0x6b,0x87,0x4c,0x44,0xdd,0xa3,0xa1,0x78,0x27,
  0x24,0x62,0x2c,0x14,0x4a,0xd5,0x6b,0xe0,0xd2,0x43,0x85,0x10,0x8d,0xb9,0x4d,0x0f
};

struct T970Geometry {
  uint64_t first, last;          // unixnu bounds on LUN 0
  uint64_t largePages;           // Data seed size in pages
  const uint8_t *seed;           // null until a seed has been reviewed
  const uint8_t *directHeader;   // null: the first install starts from a zeroed block
};

// Only these exact partitions may be written. A new tablet size needs a new reviewed row.
static const T970Geometry kT970Geometries[] = {
  { 37292800ULL, 62458623ULL, (73ULL << 30) / 4096, kT970LargeSeed, kT970DirectHeaderHash },                   // 256 GB, 96 GiB unixnu
  { 18635520ULL, 31218431ULL, (25ULL << 30) / 4096, kT970Seed128Ready ? kT970Seed128 : nullptr, nullptr },     // 128 GB, 48 GiB unixnu
};

static inline const T970Geometry *t970Geometry(uint64_t first, uint64_t last)
{
  for (const T970Geometry &g : kT970Geometries)
    if (g.first == first && g.last == last) return &g;
  return nullptr;
}
static inline uint64_t t970LargeBlocks(const T970Geometry &g)
{
  return 1 + (g.largePages + 32767) / 32768 + g.largePages;
}
static inline uint64_t t970DataStart(const T970Geometry &g) { return g.first + kT970DataOffset; }
// Last block Data may use; the 512 MiB overlay and the 1 GiB reserve follow it.
static inline uint64_t t970DataEnd(const T970Geometry &g)
{
  return g.last - kT970ReserveBlocks - kT970OverlayBlocks;
}
