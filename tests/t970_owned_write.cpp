// The real write function must refuse every block outside unixnu, even with a window open over it.
#include <cassert>
#include <cstdint>
#include <cstring>
using IOReturn = int;
constexpr int kIOReturnNotPermitted = 1, kIOReturnBadArgument = 2;
constexpr uint64_t kDataMax = 1 << 20;
constexpr unsigned kDataOffset = 0;
static uint8_t memory[kDataMax];
static struct { bool ready = true; uint8_t *virt = memory; } gHost;
static struct { unsigned logWrites; } gUfsPoll;
static struct { uint64_t lba; } gRootDiagnostic;
static bool gLogOpen = false;
static uint64_t gLogFirst = 0, gLogBlocks = 0;
static int sent = 0;
static bool hostInWindow(uint64_t, uint32_t) { return true; }
static void hostLock(bool = false) {}
static void hostUnlock() {}
static IOReturn hostScsiDir(int, uint8_t *, int, int, uint32_t, int, uint32_t *) { ++sent; return 0; }
//SOURCE
int main()
{
  const uint8_t src[8192] = {};
  assert(hostWrite4k(0, 18635520, 1, src) == kIOReturnNotPermitted);      // partition not found yet
  assert(hostWrite4k(0, 0, 1, src) == kIOReturnNotPermitted);
  gOwnedFirst = 18635520; gOwnedLast = 31218431;
  assert(hostWrite4k(0, 18635519, 1, src) == kIOReturnNotPermitted);      // last Android block
  assert(hostWrite4k(0, 18635519, 2, src) == kIOReturnNotPermitted);      // crosses the start
  assert(hostWrite4k(0, 31218431, 2, src) == kIOReturnNotPermitted);      // crosses the end
  assert(hostWrite4k(0, 31218432, 1, src) == kIOReturnNotPermitted);
  assert(hostWrite4k(0, 18635520, 0, src) == kIOReturnNotPermitted);
  assert(sent == 0);
  assert(!hostWrite4k(0, 18635520, 2, src) && !hostWrite4k(0, 31218431, 1, src) && sent == 2);
}
