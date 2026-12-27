// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
// Once the exact seed's SHNGDATA header is committed, it is the authority.
// Include after RootLayout.h and T970DataExtent.h.
#include "T970Geometry.h"
static uint64_t t970LargeDataFirst(uint32_t enabled, uint32_t reset, uint32_t direct,
                                  uint64_t first, uint64_t last, uint64_t imageBytes,
                                  uint64_t blocks, uint64_t reserve, const uint8_t *seed)
{
  const T970Geometry *g = t970Geometry(first, last);
  if (enabled != 1 || reset || direct || !g || !g->seed || !seed || memcmp(seed, g->seed, 32) ||
      imageBytes != kT970ImageBytes || blocks != t970LargeBlocks(*g) || reserve != kT970ReserveBlocks) return 0;
  const uint64_t start = t970DataStart(*g);
  return t970DataExtentSafe(first, last, start, start + blocks - 1) ? start : 0;
}
// 0 = current overlay; 1 = reviewed first-install state; -1 = refuse.
static int t970LargeHeaderState(const T970Geometry *g, const uint8_t *header, const uint8_t *digest)
{
  static const uint8_t blank[4096] = {};
  if (!g || !g->seed) return -1;
  if (memcmp(header, "SHNGDATA", 8) == 0 && le32(header + 8) == 1 &&
      le32(header + 12) == 64 && le64(header + 16) == g->largePages &&
      memcmp(header + 24, g->seed, 32) == 0 &&
      le32(header + 60) == rootCrc32(header, 60)) return 0;
  if (!g->directHeader) return memcmp(header, blank, sizeof(blank)) == 0 ? 1 : -1;
  return digest && memcmp(digest, g->directHeader, 32) == 0 ? 1 : -1;
}
