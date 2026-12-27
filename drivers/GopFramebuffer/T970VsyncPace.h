// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>

// Time until the next notification: whole panel frames closest to the configured interval.
// A 120 Hz panel feeding a 60 Hz compositor must report 16.7 ms, not 8.3 ms.
static inline uint64_t t970VsyncReportedInterval(uint64_t configured, uint64_t panel)
{
  if (!panel) return configured;
  const uint64_t frames = (configured + panel / 2) / panel;
  return panel * (frames ? frames : 1);
}
