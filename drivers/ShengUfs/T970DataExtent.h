// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>
#include "T970Geometry.h"

// Partition-relative 4 KiB policy envelopes, including their final partial block.
// The root policy loader uses the same fixed offsets and 4 KiB rounding.
static bool t970DataExtentSafe(uint64_t partitionFirst, uint64_t partitionLast,
                               uint64_t first, uint64_t last)
{
  const T970Geometry *g = t970Geometry(partitionFirst, partitionLast);
  if (!g || first < partitionFirst || first > last || last > t970DataEnd(*g))
    return false;
  const uint64_t lo = first - partitionFirst, hi = last - partitionFirst;
  const uint64_t policy0First = 5505024ULL, policy0Last = policy0First + 11593ULL - 1;
  const uint64_t policy1First = 5516624ULL, policy1Last = policy1First + 6301ULL - 1;
  return !(lo <= policy0Last && hi >= policy0First) &&
         !(lo <= policy1Last && hi >= policy1First);
}
