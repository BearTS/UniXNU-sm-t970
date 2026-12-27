#include <cassert>
#include "T970VsyncPace.h"
int main()
{
  assert(t970VsyncReportedInterval(16666667, 0) == 16666667);          // not measured yet
  assert(t970VsyncReportedInterval(16666667, 16750000) == 16750000);   // 60 Hz panel
  assert(t970VsyncReportedInterval(16666667, 8333333) == 16666666);    // 120 Hz panel, 60 Hz compositor
  assert(t970VsyncReportedInterval(8333333, 16666667) == 16666667);    // never shorter than a panel frame
}
